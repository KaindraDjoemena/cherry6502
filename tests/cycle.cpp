#include "cherry6502/cpu.h"
#include "cherry6502/bus.h"
#include "cherry6502/busDevice.h"

#include "../tests/3rd/nlohmann_json.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
#include <unordered_map>

using namespace ch6502;
using json = nlohmann::json;

// ============================================================
//  TestMemory
//  Only contains addresses listed in the test's initial.ram.
//  Records every bus transaction as it happens.
// ============================================================

struct BusCycle
{
    uint16_t    addr;
    uint8_t     val;
    std::string type;
};

class TestMemory : public BusDevice
{
public:
    std::vector<BusCycle>                 log;
    std::unordered_map<uint16_t, uint8_t> mem;
    std::vector<uint16_t>                 illegalAccesses;

    TestMemory()
    : BusDevice(0x0000, 0xFFFF)
    {}

    void load(const json& ramEntries)
    {
        mem.clear();
        log.clear();
        illegalAccesses.clear();

        for (auto& entry : ramEntries)
            mem[entry[0].get<uint16_t>()] = entry[1].get<uint8_t>();
    }

    uint8_t read(uint16_t addr) override
    {
        auto it = mem.find(addr);
        if (it == mem.end())
        {
            illegalAccesses.push_back(addr);
            log.push_back({ addr, 0xFF, "read" });
            return 0xFF;
        }

        log.push_back({ addr, it->second, "read" });
        return it->second;
    }

    void write(uint16_t addr, uint8_t val) override
    {
        mem[addr] = val;
        log.push_back({ addr, val, "write" });
    }
};

// ============================================================
//  Fixture
// ============================================================

struct Fixture
{
    TestMemory  mem;
    Bus         bus;
    CPU         cpu;

    Fixture()
    : cpu(bus)
    {
        bus.connect(&mem);
    }

    void loadTest(const json& test)
    {
        const json& initial = test["initial"];

        mem.load(initial["ram"]);

        cpu.setPC(initial["pc"].get<uint16_t>());
        cpu.setA (initial["a"] .get<uint8_t>());
        cpu.setX (initial["x"] .get<uint8_t>());
        cpu.setY (initial["y"] .get<uint8_t>());
        cpu.setSP(initial["s"] .get<uint8_t>());
        cpu.setP (initial["p"] .get<uint8_t>());
        cpu.setCycles(0);
        cpu.setIRQ(false);
        cpu.setNMI(false);
    }

    // Step exactly one instruction
    void stepInstruction()
    {
        do { cpu.tick(); }
        while (cpu.getCycles() != 0);
    }
};

// ============================================================
//  Comparison
// ============================================================

bool checkState(const Fixture& f, const json& expected, const std::string& name,
                std::ostringstream* out = nullptr)
{
    bool pass = true;
    std::ostream& os = out ? *out : std::cout;

    auto check = [&](const char* reg, uint32_t got, uint32_t exp)
    {
        if (got != exp)
        {
            os << "  [FAIL] " << name
               << " | " << reg
               << " expected $" << std::hex << std::uppercase << exp
               << " got $"      << got << "\n";
            pass = false;
        }
    };

    check("PC", f.cpu.getPC(), expected["pc"].get<uint16_t>());
    check("A",  f.cpu.getA(),  expected["a"] .get<uint8_t>());
    check("X",  f.cpu.getX(),  expected["x"] .get<uint8_t>());
    check("Y",  f.cpu.getY(),  expected["y"] .get<uint8_t>());
    check("SP", f.cpu.getSP(), expected["s"] .get<uint8_t>());
    check("P",  f.cpu.getP(),  expected["p"] .get<uint8_t>());

    for (auto& entry : expected["ram"])
    {
        uint16_t addr   = entry[0].get<uint16_t>();
        uint8_t  expVal = entry[1].get<uint8_t>();

        auto it = f.mem.mem.find(addr);
        uint8_t gotVal = (it != f.mem.mem.end()) ? it->second : 0xFF;

        if (gotVal != expVal)
        {
            os << "  [FAIL] " << name
               << " | RAM[$" << std::hex << std::uppercase << (int)addr << "]"
               << " expected $" << (int)expVal
               << " got $"      << (int)gotVal << "\n";
            pass = false;
        }
    }

    return pass;
}

bool checkCycles(const std::vector<BusCycle>& got,
                 const json&                  expected,
                 const std::string&           name,
                 std::ostringstream*          out = nullptr)
{
    bool pass = true;
    std::ostream& os = out ? *out : std::cout;

    if (got.size() != expected.size())
    {
        os << "  [FAIL] " << name
           << " | cycle count expected " << expected.size()
           << " got " << got.size() << "\n";
        return false;
    }

    for (size_t i = 0; i < expected.size(); i++)
    {
        uint16_t    expAddr = expected[i][0].get<uint16_t>();
        uint8_t     expVal  = expected[i][1].get<uint8_t>();
        std::string expType = expected[i][2].get<std::string>();

        if (got[i].addr != expAddr || got[i].val != expVal || got[i].type != expType)
        {
            os << "  [FAIL] " << name
               << " | cycle " << i << ":"
               << " expected [$" << std::hex << std::uppercase
               << expAddr << ", $" << (int)expVal << ", " << expType << "]"
               << " got [$"
               << got[i].addr << ", $" << (int)got[i].val << ", " << got[i].type << "]\n";
            pass = false;
        }
    }

    return pass;
}

// ============================================================
//  Per-file runner
// ============================================================

struct Results
{
    int passed = 0;
    int failed = 0;
};

Results runFile(const std::filesystem::path& path, bool verbose)
{
    std::ifstream f(path);
    if (!f.is_open())
    {
        std::cerr << "Failed to open " << path << "\n";
        return {};
    }

    json    tests = json::parse(f);
    Results results;
    Fixture fixture;

    for (auto& test : tests)
    {
        const std::string name = test["name"].get<std::string>();

        fixture.loadTest(test);
        fixture.stepInstruction();

        // Capture failure details into a string so we only print in verbose mode
        std::ostringstream failures;

        bool stateOk  = checkState (fixture, test["final"],          name, verbose ? nullptr : &failures);
        bool cyclesOk = checkCycles(fixture.mem.log, test["cycles"], name, verbose ? nullptr : &failures);

        if (!fixture.mem.illegalAccesses.empty())
        {
            for (uint16_t addr : fixture.mem.illegalAccesses)
            {
                if (verbose)
                    std::cout << "  [FAIL] " << name
                              << " | illegal access to $"
                              << std::hex << std::uppercase << addr << "\n";
                else
                    failures << "  [FAIL] " << name
                             << " | illegal access to $"
                             << std::hex << std::uppercase << addr << "\n";
            }
            stateOk = false;
        }

        if (stateOk && cyclesOk)
        {
            results.passed++;
        }
        else
        {
            results.failed++;
            if (verbose)
                std::cout << failures.str();
        }
    }

    return results;
}

// ============================================================
//  Main
// ============================================================

// Usage:
//   ./cycle                          run all opcodes, summary only
//   ./cycle --verbose                run all opcodes, show individual failures
//   ./cycle --verbose 10             run only opcode $10, show individual failures
//   ./cycle 10                       run only opcode $10, summary only
void printUsage()
{
    std::cout << "Usage: cycle [--verbose] [opcode]\n";
    std::cout << "  --verbose   show individual test failures\n";
    std::cout << "  opcode      hex opcode to test (e.g. '10' for $10)\n";
}

int main(int argc, char* argv[])
{
    bool        verbose  = false;
    std::string filter   = "";

    for (int i = 1; i < argc; i++)
    {
        std::string arg = argv[i];
        if (arg == "--verbose")
            verbose = true;
        else if (arg == "--help")
        {
            printUsage();
            return 0;
        }
        else
            filter = arg;   // treat anything else as opcode filter
    }

    std::filesystem::path dataDir = "tests/data/65x02-main/6502/v1";

    if (!std::filesystem::exists(dataDir))
    {
        std::cerr << "Test data not found at " << dataDir << "\n";
        std::cerr << "Clone https://github.com/SingleStepTests/65x02 into tests/data/\n";
        return 1;
    }

    std::vector<std::filesystem::path> files;
    for (auto& entry : std::filesystem::directory_iterator(dataDir))
    {
        if (entry.path().extension() != ".json")
            continue;

        // If a filter was given, only include that opcode
        if (!filter.empty() && entry.path().stem().string() != filter)
            continue;

        files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());

    if (files.empty())
    {
        std::cerr << "No test files found";
        if (!filter.empty())
            std::cerr << " for opcode $" << filter;
        std::cerr << "\n";
        return 1;
    }

    if (filter.empty())
        std::cout << "Running cycle accuracy tests (" << files.size() << " opcodes)...\n\n";
    else
        std::cout << "Running cycle accuracy tests for opcode $" << filter << "...\n\n";

    int totalPassed = 0;
    int totalFailed = 0;

    for (auto& file : files)
    {
        Results r = runFile(file, verbose);
        totalPassed += r.passed;
        totalFailed += r.failed;

        std::string opcode = file.stem().string();
        if (r.failed == 0)
            std::cout << "  $" << opcode << " PASS (" << r.passed << ")\n";
        else
            std::cout << "  $" << opcode << " FAIL ("
                      << r.failed << " failed / "
                      << (r.passed + r.failed) << ")\n";
    }

    std::cout << "\n==============================\n";
    std::cout << "  Passed : " << totalPassed << "\n";
    std::cout << "  Failed : " << totalFailed << "\n";
    std::cout << "==============================\n";

    if (totalFailed == 0)
        std::cout << "\n>> SUCCESS! All cycle accuracy tests passed.\n";
    else
        std::cout << "\n>> FAILED! " << totalFailed << " tests failed.\n";

    return totalFailed > 0 ? 1 : 0;
}