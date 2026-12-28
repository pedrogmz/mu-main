#!/usr/bin/env python3
"""The web client has no managed network library, so the __EMSCRIPTEN__ bodies in src/source/Dotnet/PacketFunctions_*.cpp
write their packets by hand; the XSL transformation that generates the rest of those files does not know them. This
check runs each of these bodies (a small interpreter for the C++ they use) with sample arguments, and compares the bytes
with what the packet definitions ask for.

The definitions come with the MUnique.OpenMU.Network.Packets package, which a checkout does not hold, so
tests/web_packet_layouts.json keeps the part this check needs. It names the package version, and the check fails when
ClientLibrary/MUnique.Client.Library.csproj uses another one. After changing the version, write it again:

    check_web_packets.py <repo root> --write-layouts <package directory>

(the package directory is <NuGet packages>/munique.openmu.network.packets/<version>) and fix the bodies it reports.

Usage: check_web_packets.py <repo root> [--write-layouts <package directory>]
"""
import json
import re
import sys
import xml.etree.ElementTree as ElementTree
from pathlib import Path

NAMESPACES = ("ClientToServer", "ConnectServer", "ChatServer")
LAYOUTS = "tests/web_packet_layouts.json"
PROJECT = "ClientLibrary/MUnique.Client.Library.csproj"
XML_PREFIX = "{http://www.munique.net/OpenMU/PacketDefinitions}"

FUNCTION = re.compile(r"^void PacketFunctions_(\w+)::Send(\w+)\((.*?)\)\n\{\n(.*?)^\}", re.DOTALL | re.MULTILINE)
WEB_BODY = re.compile(r"^#ifdef __EMSCRIPTEN__\n(.*?)^#(?:else|endif)", re.DOTALL | re.MULTILINE)

NUMBER_SIZES = {"Boolean": 1, "Byte": 1, "Enum": 1, "Short": 2, "Integer": 4, "Long": 8}


# --- The definitions -------------------------------------------------------------------------------------------------

def parameter_name(field_name):
    """As LowerCaseName in ClientLibrary/Common.xslt."""
    name = field_name[0].lower() + field_name[1:]
    return "class_" if name == "class" else name


def read_definitions(xml_text):
    packets = {}
    for packet in ElementTree.fromstring(xml_text).iter(XML_PREFIX + "Packet"):
        def value(node, name):
            return node.findtext(XML_PREFIX + name)

        fields = []
        for field in packet.iterfind(f"{XML_PREFIX}Fields/{XML_PREFIX}Field"):
            entry = {"name": parameter_name(value(field, "Name")), "type": value(field, "Type"),
                     "index": int(value(field, "Index"))}
            for key, tag in (("length", "Length"), ("shift", "LeftShifted")):
                if value(field, tag) is not None:
                    entry[key] = int(value(field, tag))
            fields.append(entry)
        layout = {"header": value(packet, "HeaderType"), "code": value(packet, "Code"), "fields": fields}
        if value(packet, "SubCode") is not None:
            layout["subCode"] = value(packet, "SubCode")
        if value(packet, "Length") is not None:
            layout["length"] = int(value(packet, "Length"))
        packets[re.sub(r"[ ()/\-:]", "", value(packet, "Name"))] = layout
    return packets


def write_layouts(root, package):
    layouts = {"version": package.name}
    for namespace in NAMESPACES:
        source = package / "content" / namespace / f"{namespace}Packets.xml"
        layouts[namespace] = read_definitions(source.read_text(encoding="utf-8-sig"))
    lines = [f'  "version": {json.dumps(layouts["version"])}']
    for namespace in NAMESPACES:
        packets = ",\n".join(f"    {json.dumps(name)}: {json.dumps(layout)}"
                             for name, layout in layouts[namespace].items())
        lines.append(f'  "{namespace}": {{\n{packets}\n  }}')
    (root / LAYOUTS).write_text("{\n" + ",\n".join(lines) + "\n}\n", encoding="utf-8", newline="\n")


# --- Sample arguments and the packet they should give ----------------------------------------------------------------

def sample_arguments(layout, seed):
    """A value for every parameter, with other bytes in every place, so a wrong offset or byte order shows."""
    arguments = {}
    byte = 0x11 + seed * 0x35
    for field in layout["fields"]:
        kind = field["type"]
        name = field["name"]
        if kind in ("String", "Binary"):
            # Longer than the field, which must cut it. A field without a length takes all of it.
            size = field["length"] + 3 if "length" in field else 6
            arguments[name] = bytes(0x21 + (byte + i) % 0x5E for i in range(size))
            byte += size
            if kind == "Binary":
                arguments[name + "ByteLength"] = size
        elif kind == "Boolean":
            arguments[name] = 1 - seed % 2
        elif "shift" in field or (kind == "Byte" and "length" in field):
            arguments[name] = (byte + seed) % (1 << field.get("length", 1))
            byte += 7
        else:
            size = number_size(kind)
            arguments[name] = int.from_bytes(bytes(1 + (byte + i * 29) % 0xFE for i in range(size)), "little")
            byte += size * 29
    return arguments


def number_size(kind):
    return NUMBER_SIZES[re.sub(r"(Little|Big)Endian$", "", kind)]


def expected_packet(layout, arguments):
    kind = int(layout["header"][:2], 16)
    header = [kind, 0] if kind in (0xC1, 0xC3) else [kind, 0, 0]
    header.append(int(layout["code"], 16))
    if "subCode" in layout:
        header.append(int(layout["subCode"], 16))

    packet = bytearray(header)

    def put(index, data):
        if len(packet) < index + len(data):
            packet.extend(bytes(index + len(data) - len(packet)))
        for i, byte in enumerate(data):
            packet[index + i] |= byte

    for field in layout["fields"]:
        value = arguments[field["name"]]
        if field["type"] == "String":
            put(field["index"], value[:field["length"]] if "length" in field else value + b"\0")
        elif field["type"] == "Binary":
            put(field["index"], value[:field["length"]] if "length" in field else value)
        else:
            order = "big" if field["type"].endswith("BigEndian") else "little"
            size = number_size(field["type"])
            put(field["index"], (value << field.get("shift", 0)).to_bytes(size, order))
    if "length" in layout:
        packet.extend(bytes(max(0, layout["length"] - len(packet))))
        del packet[layout["length"]:]
    length = len(packet)
    packet[1:len(header) - (2 if "subCode" in layout else 1)] = (
        bytes([length & 0xFF]) if kind in (0xC1, 0xC3) else length.to_bytes(2, "big"))
    return bytes(packet)


# --- The interpreter -------------------------------------------------------------------------------------------------

class Unsupported(Exception):
    pass


class Return(Exception):
    pass


class Pointer:
    """packet + offset"""
    def __init__(self, buffer, offset=0):
        self.buffer = buffer
        self.offset = offset

    def __add__(self, offset):
        return Pointer(self.buffer, self.offset + offset)


class Buffer(bytearray):
    def __add__(self, offset):
        return Pointer(self, offset)

    def data(self):
        return Pointer(self)

    def size(self):
        return len(self)


class Text(bytes):
    """A string argument (it also stands for its UTF-8 text) or a byte array argument."""
    def data(self):
        return self

    def size(self):
        return len(self)

    def __getitem__(self, index):
        # A string argument ends with a terminator.
        return 0 if isinstance(index, int) and index == len(self) else bytes.__getitem__(self, index)


def split_top_level(text, separator):
    parts, depth, start = [], 0, 0
    for i, c in enumerate(text):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif c == separator and depth == 0:
            parts.append(text[start:i])
            start = i + 1
    return parts + [text[start:]]


def to_python(expression):
    """A C++ expression as a Python one."""
    expression = re.sub(r"static_cast<\s*BYTE\s*>", "BYTE", expression.strip())
    expression = re.sub(r"static_cast<[^<>]*>", "INT", expression)
    expression = expression.replace("this->GetHandle()", "0").replace("nullptr", "None")
    expression = re.sub(r"\bstd::string\(\)", "EMPTY", expression)
    expression = expression.replace("Core::Text::ToUtf8", "ToUtf8")
    expression = expression.replace("&&", " and ").replace("||", " or ")
    expression = re.sub(r"!(?!=)", " not ", expression)
    expression = re.sub(r"\b(0x[0-9A-Fa-f]+|\d+)[uU]?[lL]*\b", r"\1", expression)
    return ternaries(expression)


def ternaries(expression):
    """Every a ? b : c, also the ones in parentheses, as Python writes it."""
    out, i = "", 0
    while i < len(expression):
        if expression[i] in "([":
            depth, end = 0, i
            while True:
                depth += (expression[end] in "([") - (expression[end] in ")]")
                if depth == 0:
                    break
                end += 1
            inner = ",".join(ternaries(part) for part in split_top_level(expression[i + 1:end], ","))
            out += expression[i] + inner + expression[end]
            i = end + 1
        else:
            out += expression[i]
            i += 1
    condition = split_top_level(out, "?")
    if len(condition) == 1:
        return out
    values = split_top_level("?".join(condition[1:]), ":")
    return f"(({values[0].strip()}) if ({condition[0].strip()}) else ({':'.join(values[1:]).strip()}))"


def read_block(text, position):
    """The statements in the braces that open at position, and the position after them."""
    depth = 0
    for i in range(position, len(text)):
        depth += (text[i] == "{") - (text[i] == "}")
        if depth == 0:
            return text[position + 1:i], i + 1
    raise Unsupported("unbalanced braces")


def read_parentheses(text, position):
    depth = 0
    for i in range(position, len(text)):
        depth += (text[i] == "(") - (text[i] == ")")
        if depth == 0:
            return text[position + 1:i], i + 1
    raise Unsupported("unbalanced parentheses")


class Interpreter:
    BUFFER = re.compile(r"^(?:const )?BYTE (\w+)\[([^\]]+)\] = \{(.*)\}$", re.DOTALL)
    VECTOR = re.compile(r"^std::vector<BYTE> (\w+)\((.*), 0\)$", re.DOTALL)
    VARIABLE = re.compile(r"^(?:constexpr |const )*(?:std::size_t|std::string|size_t|uint\d+_t|int32_t|int|unsigned|auto|BYTE)"
                          r" (\w+) =\s*(.*)$", re.DOTALL)
    ELEMENT = re.compile(r"^(\w+)\[(.*?)\] (=|\|=) (.*)$", re.DOTALL)

    def __init__(self, arguments, functions):
        self.functions = functions
        self.sent = []
        self.variables = dict(arguments)
        self.builtins = {
            "__builtins__": {}, "BYTE": lambda value: int(value) & 0xFF, "INT": int, "EMPTY": Text(),
            "ToUtf8": lambda text: text, "Utf8LengthAtMost": lambda text, most: min(len(text), most),
            "sizeof": len, "memcpy": self.copy, "Connection_SendRaw": self.send,
        }
        for name in functions:
            self.builtins[name] = lambda *values, name=name: self.call(name, values)

    def evaluate(self, expression):
        try:
            return eval(to_python(expression), self.builtins, self.variables)  # pylint: disable=eval-used
        except (Unsupported, Return):
            raise
        except Exception as error:
            raise Unsupported(f"{expression.strip()!r}: {error}") from error

    @staticmethod
    def copy(target, source, length):
        target = target if isinstance(target, Pointer) else Pointer(target)
        if target.offset + length > len(target.buffer):
            raise Unsupported(f"memcpy of {length} bytes to {target.offset} ends after the packet")
        target.buffer[target.offset:target.offset + length] = bytes(source)[:length]

    def send(self, _handle, packet, length):
        packet = packet.buffer if isinstance(packet, Pointer) else packet
        self.sent.append(bytes(packet[:length]))

    def call(self, name, values):
        parameters, body = self.functions[name]
        inner = Interpreter(dict(zip(parameters, values)), self.functions)
        inner.run_all(body)
        self.sent += inner.sent

    def run_all(self, text):
        try:
            self.run(text)
        except Return:
            pass

    def run(self, text):
        position = 0
        while True:
            while position < len(text) and text[position].isspace():
                position += 1
            if position == len(text):
                return
            control = re.compile(r"(if|for|while)\s*(?=\()").match(text, position)
            if control:
                head, position = read_parentheses(text, control.end())
                position = text.index("{", position)
                body, position = read_block(text, position)
                if re.compile(r"\s*else\b").match(text, position):
                    raise Unsupported("else")
                self.run_control(control[1], head, body)
                continue
            end = position + len(split_top_level(text[position:], ";")[0])
            self.run_statement(" ".join(text[position:end].split()))
            position = end + 1

    def run_control(self, keyword, head, body):
        if keyword == "if":
            if self.evaluate(head):
                self.run(body)
            return
        first, condition, step = (None, head, None) if keyword == "while" else head.split(";")
        if first:
            self.run_statement(first.strip())
        while self.evaluate(condition):
            self.run(body)
            if step:
                counter = re.fullmatch(r"\s*(?:\+\+(\w+)|(\w+)\+\+)\s*", step)
                if not counter:
                    raise Unsupported(step)
                self.variables[counter[1] or counter[2]] += 1

    def run_statement(self, statement):
        if statement == "return":
            raise Return
        if match := self.BUFFER.match(statement):
            values = [self.evaluate(value) for value in split_top_level(match[3], ",") if value.strip()]
            buffer = Buffer(self.evaluate(match[2]))
            if len(values) > len(buffer):
                raise Unsupported("more values than bytes in the packet")
            buffer[:len(values)] = bytes(value & 0xFF for value in values)
            self.variables[match[1]] = buffer
        elif match := self.VECTOR.match(statement):
            self.variables[match[1]] = Buffer(self.evaluate(match[2]))
        elif match := self.VARIABLE.match(statement):
            self.variables[match[1]] = self.evaluate(match[2])
        elif match := self.ELEMENT.match(statement):
            index, value = self.evaluate(match[2]), self.evaluate(match[4]) & 0xFF
            buffer = self.variables[match[1]]
            if index >= len(buffer):
                raise Unsupported(f"writes byte {index} of a packet of {len(buffer)}")
            buffer[index] = value if match[3] == "=" else buffer[index] | value
        else:
            self.evaluate(statement)


# --- The comparison --------------------------------------------------------------------------------------------------

def without_comments(text):
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.DOTALL)


def helper_functions(source):
    """The packet writers which several bodies share (SendChatPacket)."""
    functions = {}
    for match in re.finditer(r"^void (Send\w+)\((.*?)\)\n\{\n(.*?)^\}", source, re.DOTALL | re.MULTILINE):
        functions[match[1]] = (parameter_names(match[2]), match[3])
    return functions


def parameter_names(parameters):
    return [parameter.split()[-1].lstrip("*") for parameter in parameters.split(",") if parameter.strip()]


def describe(expected, sent, layout):
    if len(expected) != len(sent):
        return f"sends {len(sent)} bytes, the definition has {len(expected)}"
    index = next(i for i, (a, b) in enumerate(zip(expected, sent)) if a != b)
    owner = next((field["name"] for field in reversed(layout["fields"]) if field["index"] <= index), "header")
    return f"byte {index} ({owner}) is 0x{sent[index]:02X}, the definition gives 0x{expected[index]:02X}"


def body_problem(layout, body, functions):
    for seed in range(4):
        arguments = sample_arguments(layout, seed)
        interpreter = Interpreter({name: Text(value) if isinstance(value, bytes) else value
                                   for name, value in arguments.items()}, functions)
        try:
            interpreter.run_all(body)
        except Unsupported as error:
            return f"cannot be checked: {error}"
        if len(interpreter.sent) != 1:
            return f"sends {len(interpreter.sent)} packets"
        expected = expected_packet(layout, arguments)
        if interpreter.sent[0] != expected:
            return describe(expected, interpreter.sent[0], layout)
    return None


def source_problems(path, text, packets):
    text = without_comments(text.replace("\r\n", "\n"))
    functions = helper_functions(text)
    problems = []
    for _, name, _, function_body in FUNCTION.findall(text):
        body = WEB_BODY.search(function_body)
        if not body:
            continue
        problem = body_problem(packets[name], body[1], functions) if name in packets else "has no definition"
        if problem:
            problems.append(f"{path}: Send{name}, web client: {problem}")
    return problems


def web_body_count(text):
    return sum(bool(WEB_BODY.search(match[3])) for match in FUNCTION.findall(text.replace("\r\n", "\n")))


def problems_in(root):
    layouts = json.loads((root / LAYOUTS).read_text(encoding="utf-8"))
    version = re.search(r"<OpenMuPacketsVersion>(.*?)<", (root / PROJECT).read_text(encoding="utf-8-sig"))[1]
    if version != layouts["version"]:
        return [f"{LAYOUTS}: is of the packet definitions {layouts['version']}, {PROJECT} uses {version}; write it "
                "again with --write-layouts"]
    problems = []
    for namespace in NAMESPACES:
        path = f"src/source/Dotnet/PacketFunctions_{namespace}.cpp"
        text = (root / path).read_text(encoding="utf-8-sig")
        # Running the transformation again leaves the generated file without them.
        if namespace == "ClientToServer" and not web_body_count(text):
            problems.append(f"{path}: has no __EMSCRIPTEN__ bodies; the web client could not send anything")
        problems += source_problems(path, text, layouts[namespace])
    return problems


def main(argv):
    if len(argv) not in (2, 4) or (len(argv) == 4 and argv[2] != "--write-layouts"):
        print(__doc__)
        return 2
    root = Path(argv[1]).resolve()
    if len(argv) == 4:
        write_layouts(root, Path(argv[3]).resolve())
    problems = problems_in(root)
    for problem in problems:
        print(problem)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
