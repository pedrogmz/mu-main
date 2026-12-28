#!/usr/bin/env python3
"""check_web_packets.py against throwaway source trees."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parent / "check_web_packets.py"

DEFINITIONS = """<PacketDefinitions xmlns="http://www.munique.net/OpenMU/PacketDefinitions"><Packets>{}</Packets></PacketDefinitions>"""
GIFT = """<Packet><HeaderType>C1HeaderWithSubCode</HeaderType><Code>D2</Code><SubCode>04</SubCode><Name>Gift</Name>
<Length>14</Length><Fields>
<Field><Index>4</Index><Type>ShortBigEndian</Type><Name>Item</Name></Field>
<Field><Index>6</Index><Type>IntegerLittleEndian</Type><Name>Coin</Name></Field>
<Field><Index>10</Index><Type>String</Type><Name>Receiver</Name><Length>4</Length></Field>
</Fields></Packet>"""
BODY = """    // The receiver is cut; the item is big-endian.
    const std::string text = Core::Text::ToUtf8(receiver);
    if (receiver == nullptr)
    {
        return;
    }
    BYTE packet[14] = { 0xC1, 0x0E, 0xD2, 0x04 };
    packet[4] = static_cast<BYTE>((item >> 8) & 0xFF);
    packet[5] = static_cast<BYTE>(item & 0xFF);
    for (int i = 0; i < 4; ++i)
    {
        packet[6 + i] = static_cast<BYTE>((coin >> (8 * i)) & 0xFF);
    }
    memcpy(packet + 10, text.data(), Utf8LengthAtMost(text, 4));
    Connection_SendRaw(this->GetHandle(), packet, sizeof(packet));
"""
FUNCTION = """void PacketFunctions_ClientToServer::SendGift(uint16_t item, uint32_t coin, const char16_t* receiver)
{{
#ifdef __EMSCRIPTEN__
{}#else
    dotnet_SendGift(this->GetHandle(), item, coin, receiver);
#endif
}}
"""


class CheckWebPacketsTests(unittest.TestCase):
    def run_check(self, body=BODY, source=None, used_version="1.0.0"):
        with tempfile.TemporaryDirectory() as folder:
            root, package = Path(folder, "repo"), Path(folder, "packets", "1.0.0")
            (root / "tests").mkdir(parents=True)
            for namespace in ("ClientToServer", "ConnectServer", "ChatServer"):
                definitions = package / "content" / namespace / f"{namespace}Packets.xml"
                definitions.parent.mkdir(parents=True)
                definitions.write_text(DEFINITIONS.format(GIFT if namespace == "ClientToServer" else ""),
                                       encoding="utf-8")
                path = root / "src" / "source" / "Dotnet" / f"PacketFunctions_{namespace}.cpp"
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text((source or FUNCTION.format(body)) if namespace == "ClientToServer" else "",
                                encoding="utf-8")
            project = root / "ClientLibrary" / "MUnique.Client.Library.csproj"
            project.parent.mkdir()
            project.write_text("<OpenMuPacketsVersion>1.0.0</OpenMuPacketsVersion>", encoding="utf-8")
            command = [sys.executable, str(SCRIPT), str(root)]
            subprocess.run(command + ["--write-layouts", str(package)], capture_output=True, check=False)
            project.write_text(f"<OpenMuPacketsVersion>{used_version}</OpenMuPacketsVersion>", encoding="utf-8")
            return subprocess.run(command, capture_output=True, text=True, check=False)

    def assert_problem(self, result, text):
        self.assertEqual(result.returncode, 1, result.stdout + result.stderr)
        self.assertIn(text, result.stdout)

    def test_a_body_that_follows_the_definition_passes(self):
        result = self.run_check()
        self.assertEqual((result.returncode, result.stdout), (0, ""), result.stderr)

    def test_another_length_fails(self):
        self.assert_problem(self.run_check(BODY.replace("packet[14]", "packet[15]")),
                            "SendGift, web client: sends 15 bytes, the definition has 14")

    def test_another_byte_order_fails(self):
        swapped = BODY.replace("packet[4]", "packet[X]").replace("packet[5]", "packet[4]").replace("[X]", "[5]")
        self.assert_problem(self.run_check(swapped), "byte 4 (item)")

    def test_another_offset_fails(self):
        self.assert_problem(self.run_check(BODY.replace("packet + 10, text.data(), Utf8LengthAtMost(text, 4)",
                                                        "packet + 11, text.data(), Utf8LengthAtMost(text, 3)")),
                            "byte 10 (receiver)")

    def test_writing_after_the_packet_fails(self):
        self.assert_problem(self.run_check(BODY.replace("(text, 4)", "(text, 5)")), "ends after the packet")

    def test_a_body_it_cannot_read_fails(self):
        self.assert_problem(self.run_check(BODY + "    SomethingElse(packet);\n"), "cannot be checked")

    def test_another_package_version_fails(self):
        self.assert_problem(self.run_check(used_version="1.1.0"), "--write-layouts")

    def test_a_generated_file_without_web_bodies_fails(self):
        self.assert_problem(self.run_check(source="void PacketFunctions_ClientToServer::SendGift()\n{\n    x();\n}\n"),
                            "has no __EMSCRIPTEN__ bodies")


if __name__ == "__main__":
    unittest.main()
