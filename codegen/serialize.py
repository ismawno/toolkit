from generator import CPPGenerator
from parser import ControlMacros, MacroPair, ClassCollection, Field, Class
from orchestrator import CPPOrchestrator
from argparse import ArgumentParser, Namespace
from pathlib import Path

import sys

sys.path.append(str(Path(__file__).parent.parent.parent))

from convoy import Convoy


def parse_arguments() -> Namespace:
    desc = """
    This python script takes in a C++ file and scans it for classes/structs marked with the
    toolkit macro TKIT_SERIALIZE_DECLARE. If it finds any instance of this macro, it will generate
    another C++ file containing a template specialization of a special serialization class (called YamlCodec)
    which will contain the necessary code to serialize and deserialize the class members for the specified backend.

    It is also possible to group fields with the macros TKIT_SERIALIZE_GROUP_BEGIN and TKIT_SERIALIZE_GROUP_END,
    so that they may receive special treatment when serializing/deserializing through options passed as macro arguments
    such as: TKIT_SERIALIZE_GROUP_BEGIN("MyGroup", "--skip-if-missing", "serialize-as int").

    The list of options is the following:

    skip-if-missing: When deserializing, check if the field exists. If it doesnt, skip it silently.
    only-serialize: Create only serialization code for the selected fields.
    only-deserialize: Create only deserialization code for the selected fields.
    serialize-as <type>: Override the type of the selected fields and parse them with the specified one when serializing.
    deserialize-as <type>: Override the type of the selected fields and parse them with the specified one when deserializing.

    If some fields must be left out, the macros TKIT_SERIALIZE_IGNORE_BEGIN and TKIT_SERIALIZE_IGNORE_END can also
    be used.
    """
    parser = ArgumentParser(description=desc)
    CPPOrchestrator.setup_cli_arguments(parser, add_verbose=True)
    parser.add_argument(
        "-b",
        "--backend",
        type=str,
        default="yaml",
        help="The serialization format to use. Currently, the only one supported is yaml.",
    )
    return parser.parse_args()


Convoy.program_label = "SERIALIZE"
args = parse_arguments()
Convoy.is_verbose = args.verbose

backend: str = args.backend.strip()
if backend != "yaml":
    Convoy.exit_error(
        f"The serialization backend <bold>{backend}</bold> is not supported. Currently, only <bold>yaml</bold> is supported."
    )

gpair = MacroPair(
    f"TKIT_{backend.upper()}_SERIALIZE_GROUP_BEGIN",
    f"TKIT_{backend.upper()}_SERIALIZE_GROUP_END",
)
ipair = MacroPair(
    f"TKIT_{backend.upper()}_SERIALIZE_IGNORE_BEGIN",
    f"TKIT_{backend.upper()}_SERIALIZE_IGNORE_END",
)
macros = ControlMacros(
    f"TKIT_{backend.upper()}_SERIALIZE_DECLARE",
    f"TKIT_{backend.upper()}_SERIALIZE_DECLARE_ENUM",
    gpair,
    ipair,
)
orchestrator = CPPOrchestrator.from_cli_arguments(args, macros=macros)

options = ["skip-if-missing", "only-serialize", "only-deserialize", "serialize-as", "deserialize-as"]


def in_options(candidate: str, opts: list[str], /) -> bool:
    for op in opts:
        if op in candidate or candidate in op:
            return True
    return False


def ensure_options_consistency(options: list[str], /) -> None:
    if in_options("only-serialize", options) and in_options("only-deserialize", options):
        Convoy.exit_error(
            "Cannot have <bold>only-serialize</bold> and <bold>only-deserialize</bold> options at the same time."
        )


def get_fields_with_options(clsinfo: Class, /) -> list[tuple[Field, list[str]]]:
    result = []
    for field in clsinfo.fields.fields:
        opts = []
        for group in field.groups:
            for opt in group.properties:
                if not in_options(opt, options):
                    Convoy.exit_error(
                        f"Unrecognized serialization option for group <bold>{group}</bold>: <bold>{opt}</bold>."
                    )
                if opt not in opts:
                    opts.append(opt)

        ensure_options_consistency(opts)
        result.append((field, opts))

    return result


def generate_serialization_code(hpp: CPPGenerator, classes: ClassCollection) -> None:
    hpp.include(f"tkit/serialization/{backend}/codec.hpp", quotes=True)
    hpp.include("tkit/container/tier_array.hpp")
    if classes.enums:
        hpp.include(f"tkit/utils/debug.hpp", quotes=True)
        hpp.include("string")

    with hpp.scope(f"namespace TKit", indent=0):
        for enum in classes.enums:
            for namespace in enum.namespaces:
                if namespace != "TKit":
                    hpp(f"using namespace {namespace};", unique_line=True)

            with hpp.doc():
                hpp.brief(
                    f"This is an auto-generated specialization of the placeholder `TKit::YamlCodec` struct containing {backend} serialization code for `{enum.id.identifier}`."
                )
                hpp(
                    f"For serialization to work, this file must be included before any `TKit::YamlCodec` instantiations occur. If `{enum.id.identifier}` also includes fields that have automatic serialization code, such files must also be included."
                )
            with hpp.scope(
                f"template <> struct YamlCodec<{enum.id.name}>",
                closer="};",
            ):
                with hpp.doc():
                    hpp.brief(f"Encode an instance of type `{enum.id.name}` into a `YamlNode` (serialization step).")
                    hpp.param("node", "The node to write into.")
                    hpp.param("instance", f"An instance of type `{enum.id.name}`.")

                with hpp.scope(f"static void Encode(YamlNode &node, const {enum.id.name} &instance)"):
                    with hpp.scope(f"switch (instance)"):
                        for entry in enum.values:
                            with hpp.scope(f"case {enum.id.name}::{entry}:", delimiters=False):
                                hpp(f'node << "{entry}";')
                                hpp("break;")
                        with hpp.scope(f"default:", delimiters=False):
                            hpp(
                                f'TKIT_FATAL("[TOOLKIT][YAML] Cannot encode unknown value {{}} of enum `{enum.id.identifier}`", i64(instance));'
                            )

                with hpp.doc():
                    hpp.brief(
                        f"Decode an instance of type `{enum.id.identifier}` from a `YamlNode` (deserialization step)."
                    )
                    hpp.param("node", "A node with serialization information.")
                    hpp.param("instance", f"An instance of type `{enum.id.identifier}`.")

                with hpp.scope(
                    f"TKIT_NO_DISCARD static YamlReadResult Decode(const ConstYamlNode &node, {enum.id.identifier} &instance)"
                ):
                    hpp(f"std::string val;")
                    hpp(f"const YamlReadResult res = node.TryRead(val);")

                    with hpp.scope("if (!res)", delimiters=False):
                        hpp("return res;")

                    for entry in enum.values:
                        with hpp.scope(f'if (val == "{entry}")'):
                            hpp(f"instance = {enum.id.identifier}::{entry};")
                            hpp(f"return YamlReadResult::Ok();")

                    expected = ", ".join(enum.values)
                    hpp(
                        f"return YamlReadResult::Error(node.GetId(), YamlString::Format(\"[TOOLKIT][SERIALIZE] Unknown value '{{}}' for enum `{enum.id.identifier}`. Expected one of: {expected}\", val));"
                    )

        for clsinfo in classes.classes:
            fields = get_fields_with_options(clsinfo)
            single = len(fields) == 1

            for namespace in clsinfo.namespaces:
                if namespace != "TKit":
                    hpp(f"using namespace {namespace};", unique_line=True)

            with hpp.doc():
                hpp.brief(
                    f"This is an auto-generated specialization of the placeholder `TKit::YamlCodec` struct containing {backend} serialization code for `{clsinfo.id.identifier}`."
                )
                hpp(
                    f"For serialization to work, this file must be included before any `TKit::YamlCodec` instantiations occur. If `{clsinfo.id.identifier}` also includes fields that have automatic serialization code, such files must also be included."
                )
                hpp(
                    f"You may customize how each field gets (de)serialized by grouping them with the macro pair `{gpair.begin}` and `{gpair.end}`, and adding options to the group to modify the generated code for the (de)serialization of those fields. The available options are the following:"
                )
                hpp(
                    "- skip-if-missing: In deserialization, if the field is not found, skip it instead of raising a runtime error."
                )
                hpp("- only-serialize: Only serialize selected fields.")
                hpp("- only-deserialize: Only deserialize selected fields.")
                hpp("- serialize-as <type>: Override the field's type and use the provided one when serializing.")
                hpp("- deserialize-as <type>: Override the field's type and use the provided one when deserializing.")
                hpp(
                    f'You may specify the above options with the group begin macro: `{gpair.begin}("GroupName", "--skip-if-missing", "serialize-as int")`.'
                )

            with hpp.scope(
                f"template <{clsinfo.id.templdecl if clsinfo.id.templdecl is not None else ''}> struct YamlCodec<{clsinfo.id.identifier}>",
                closer="};",
            ):
                if not fields:
                    hpp.comment(f"The {clsinfo.id.ctype} `{clsinfo.id.identifier}` had no fields!")
                    continue

                with hpp.doc():
                    hpp.brief(
                        f"Encode an instance of type `{clsinfo.id.identifier}` into a `YamlNode` (serialization step)."
                    )
                    hpp.param("node", "The node to write into.")
                    hpp.param("instance", f"An instance of type `{clsinfo.id.identifier}`.")

                with hpp.scope(f"static void Encode(YamlNode &node, const {clsinfo.id.identifier} &instance)"):
                    for field, options in fields:
                        if in_options("only-deserialize", options):
                            hpp.comment(f"Skipping {field.name} - It has been set as deserialization only")
                            continue

                        vtype = None
                        for opt in options:
                            if "serialize-as" in opt:
                                try:
                                    vtype = opt.split(" ", 1)[1]
                                    hpp.comment(f"The field type of `{field.name}` has been overriden by `{vtype}`.")
                                    break
                                except IndexError:
                                    Convoy.exit_error(
                                        f"Failed to parse option: <bold>serialize-as</bold>. Expected type name, but received: <bold>{opt}</bold>. Usage example: <bold>--serialize-as MyDesiredTypeName</bold>"
                                    )

                        target = "node" if single else f'node["{field.name}"]'
                        if vtype is None:
                            hpp(f"{target} << instance.{field.name};")
                        else:
                            hpp(f"{target} << scast<{vtype}>(instance.{field.name});")
                with hpp.doc():
                    hpp.brief(
                        f"Decode an instance of type `{clsinfo.id.identifier}` from a `ConstYamlNode` (deserialization step)."
                    )
                    hpp.param("node", "A node with serialization information.")
                    hpp.param("instance", f"An instance of type `{clsinfo.id.identifier}`.")

                with hpp.scope(
                    f"static YamlReadResult Decode(const ConstYamlNode &node, {clsinfo.id.identifier} &instance)"
                ):
                    for field, options in fields:
                        if in_options("only-serialize", options):
                            hpp.comment(f"Skipping `{field.name}` - It has been set as serialization only")
                            continue

                        vtype = field.vtype
                        for opt in options:
                            if "deserialize-as" in opt:
                                try:
                                    vtype = opt.split(" ", 1)[1]
                                    hpp.comment(f"The field type of `{field.name}` has been overriden by `{vtype}`.")
                                    break
                                except IndexError:
                                    Convoy.exit_error(
                                        f"Failed to parse option: <bold>deserialize-as</bold>. Expected type name, but received: <bold>{opt}</bold>. Usage example: <bold>--deserialize-as MyDesiredTypeName</bold>"
                                    )

                        if single:
                            hpp(f"{vtype} val_{field.name};")
                            hpp(f"const YamlReadResult res_{field.name} = node.TryRead(val_{field.name});")
                            with hpp.scope(f"if (!res_{field.name})", delimiters=False):
                                hpp(
                                    f'return YamlReadResult::Error(res_{field.name}.GetError().NodeId, YamlString::Format("[TOOLKIT][SERIALIZE] Failed to decode `{clsinfo.id.identifier}` (single field `{field.name}`): {{}}", res_{field.name}.GetError().Message));'
                                )
                            hpp(f"instance.{field.name} = val_{field.name};")
                            continue
                        if in_options("skip-if-missing", options):
                            with hpp.scope(f'if (node.HasChild("{field.name}"))'):
                                hpp(f"{vtype} val;")
                                hpp(f'const YamlReadResult res = node["{field.name}"].TryRead(val);')

                                with hpp.scope("if (!res)", delimiters=False):
                                    hpp(
                                        f'return YamlReadResult::Error(res.GetError().NodeId, YamlString::Format("[TOOLKIT][SERIALIZE] Failed to decode field `{field.name}` of `{clsinfo.id.identifier}`: {{}}", res.GetError().Message));'
                                    )

                                hpp(f"instance.{field.name} = val;")
                        else:
                            with hpp.scope(f'if (!node.HasChild("{field.name}"))', delimiters=False):
                                hpp(
                                    f'return YamlReadResult::Error(node.GetId(), "[TOOLKIT][SERIALIZE] Missing required field `{field.name}` while decoding `{clsinfo.id.identifier}`");'
                                )

                            hpp(f"{vtype} val_{field.name};")
                            hpp(
                                f'const YamlReadResult res_{field.name} = node["{field.name}"].TryRead(val_{field.name});'
                            )

                            with hpp.scope(f"if (!res_{field.name})", delimiters=False):
                                hpp(
                                    f'return YamlReadResult::Error(res_{field.name}.GetError().NodeId, YamlString::Format("[TOOLKIT][SERIALIZE] Failed to decode field `{field.name}` of `{clsinfo.id.identifier}`: {{}}", res_{field.name}.GetError().Message));'
                                )

                            hpp(f"instance.{field.name} = val_{field.name};")

                    hpp("return YamlReadResult::Ok();")


orchestrator.generate(generate_serialization_code, disclaimer="serialize.py")

Convoy.exit_ok()
