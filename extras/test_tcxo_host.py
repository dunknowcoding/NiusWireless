# Run with the diff applied first; only needs Python 3 and a host C++ compiler.
from pathlib import Path
import subprocess,sys,tempfile
source=Path(sys.argv[1] if len(sys.argv)>1 else Path(__file__).resolve().parents[1],"src/modules/LoRa/NiusLoRaSX126x.cpp").read_text(encoding="utf-8")
start=source.index("uint8_t NiusLoRaSX126x::setTCXO(")
end=source.index("\nvoid NiusLoRaSX126x::handleDIO1",start)
with tempfile.TemporaryDirectory() as directory:
    unit=Path(directory,"test.cpp")
    exe=Path(directory,"test")
    unit.write_text("#include <cassert>\n#include <cstdint>\n#include <initializer_list>\n#include <vector>\n#include <limits>\nusing std::uint8_t;\nusing std::uint32_t;\nconstexpr uint8_t NIUS_LORA_OK = 0, NIUS_LORA_ERR_PARAM = 7;\nconstexpr uint8_t SX126X_CMD_SET_DIO3_AS_TCXO_CTRL = 0x97;\nstruct NiusLoRaSX126x {\n    std::vector<uint8_t> bus;\n    int standbys = 0;\n    void standby() { ++standbys; }\n    void sendCommand(uint8_t c, uint8_t *p, uint8_t n) {\n        bus.push_back(c); bus.insert(bus.end(), p, p+n);\n    }\n    uint8_t setTCXO(float voltage, uint32_t delayMs);\n};\n"+source[start:end]+"int main() {\n    NiusLoRaSX126x radio;\n    auto expect = [&radio](float voltage, uint32_t ms, std::initializer_list<uint8_t> bytes) {\n        radio.bus.clear();\n        assert(radio.setTCXO(voltage, ms) == NIUS_LORA_OK);\n        assert(radio.bus == std::vector<uint8_t>(bytes));\n    };\n    const float nominal[] = {1.6f, 1.7f, 1.8f, 2.2f, 2.4f, 2.7f, 3.0f, 3.3f};\n    for (uint8_t i = 0; i < 8; ++i) expect(nominal[i], 5, {0x97, i, 0, 1, 0x40});\n    expect(3.3f, 262143, {0x97, 7, 0xff, 0xff, 0xc0});\n    expect(1.8f, 100, {0x97, 2, 0, 0x19, 0});\n    expect(1.8f, 0, {0x97, 2, 0, 0, 0});\n    expect(0.0f, 0, {});\n    assert(radio.standbys == 1);\n    assert(radio.setTCXO(1.8f, 262144) == NIUS_LORA_ERR_PARAM && radio.bus.empty());\n    assert(radio.setTCXO(2.0f, 5) == NIUS_LORA_ERR_PARAM && radio.bus.empty());\n    assert(radio.setTCXO(std::numeric_limits<float>::quiet_NaN(), 5) == NIUS_LORA_ERR_PARAM && radio.bus.empty());\n    assert(radio.setTCXO(4.0f, 5) == NIUS_LORA_ERR_PARAM && radio.bus.empty());\n}\n",encoding="utf-8")
    subprocess.run(["g++","-std=c++11","-Wall","-Wextra","-Werror",str(unit),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
print("PASS: setTCXO exact command bytes, legacy standby and rejection (fake SPI sink)")

