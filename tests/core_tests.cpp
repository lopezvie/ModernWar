// Standalone regression checks for the C++ core. Excludes the console entry point.
#include "TurnController.h"

#include <cstdint>
#include <iostream>
#include <limits>
#include <string>

namespace {
using namespace ModernWarCore;

WorldState fixture()
{
    // IDs are deliberately out of order, nonconsecutive and different from indices.
    return {1, {{83, "C", 30, 0, 11, 4, 1},
                {17, "A", 20, 0,  5, 7, 3},
                {42, "B", 10, 0,  8, 2, 5}}};
}

bool sameWorld(const WorldState& a, const WorldState& b)
{
    if (a.TurnNumber != b.TurnNumber || a.Nations.size() != b.Nations.size())
        return false;

    for (std::size_t i = 0; i < a.Nations.size(); ++i) {
        const auto& left = a.Nations[i];
        const auto& right = b.Nations[i];
        if (left.NationId != right.NationId || left.DisplayName != right.DisplayName ||
            left.Treasury != right.Treasury || left.StrategicScore != right.StrategicScore ||
            left.CapitalTerritoryId != right.CapitalTerritoryId ||
            left.IncomePerTurn != right.IncomePerTurn ||
            left.ExpensesPerTurn != right.ExpensesPerTurn)
            return false;
    }
    return true;
}

int passed = 0;
int failed = 0;

void check(bool condition, const char* name)
{
    if (condition) {
        ++passed;
    } else {
        ++failed;
        std::cerr << "FAIL  " << name << '\n';
    }
}

template<class Operation>
void expectRejection(WorldState world, Operation op, const char* name)
{
    const WorldState before = world;
    const std::string error = op(world);
    check(!error.empty() && sameWorld(before, world), name);
}

void checkTransfers()
{
    WorldState world = fixture();
    WorldState expected = world;
    expected.Nations[1].Treasury = 15;
    expected.Nations[2].Treasury = 15;
    check(TransferTreasury(world, 17, 42, 5).empty() && sameWorld(expected, world),
          "Transfer by ID changes only the two balances");

    world = fixture();
    expected = world;
    expected.Nations[0].Treasury = 50;
    expected.Nations[1].Treasury = 0;
    check(TransferTreasury(world, 17, 83, 20).empty() && sameWorld(expected, world),
          "Transfer the entire available balance");

    const auto transfer = [](auto from, auto to, auto amount) {
        return [=](WorldState& w) { return TransferTreasury(w, from, to, amount); };
    };
    expectRejection(fixture(), transfer(17, 17, 1), "Same source and destination");
    expectRejection(fixture(), transfer(99, 17, 1), "Missing source");
    expectRejection(fixture(), transfer(17, 99, 1), "Missing destination");
    expectRejection(fixture(), transfer(17, 42, 0), "Zero amount");
    expectRejection(fixture(), transfer(17, 42, -1), "Negative amount");
    expectRejection(fixture(), transfer(17, 42, 21), "Insufficient funds");

    world = fixture();
    world.Nations[2].Treasury = std::numeric_limits<std::int64_t>::max();
    expectRejection(world, transfer(17, 42, 1), "Failed credit rolls back source debit");
}

void checkTurns()
{
    WorldState world = fixture();
    WorldState expected = world;
    expected.TurnNumber = 2;
    expected.Nations[0].Treasury = 33;
    expected.Nations[1].Treasury = 24;
    expected.Nations[2].Treasury = 7;
    check(AdvanceTurn(world).empty() && sameWorld(expected, world),
          "Income and expenses settle exactly once");

    world = fixture();
    world.Nations.back().ExpensesPerTurn = 13;
    expectRejection(world, AdvanceTurn, "Last nation cannot pay, entire turn rolls back");

    world = fixture();
    world.Nations.back().Treasury = std::numeric_limits<std::int64_t>::max();
    expectRejection(world, AdvanceTurn, "Income overflow rolls back all nations");

    world = fixture();
    world.TurnNumber = 0;
    expectRejection(world, AdvanceTurn, "Turn zero is invalid");
    world.TurnNumber = std::numeric_limits<std::uint32_t>::max();
    expectRejection(world, AdvanceTurn, "Turn counter cannot wrap");

    world = fixture();
    world.Nations[2].NationId = world.Nations[0].NationId;
    expectRejection(world, AdvanceTurn, "Duplicate nation ID");
    world = fixture();
    world.Nations[2].CapitalTerritoryId = world.Nations[0].CapitalTerritoryId;
    expectRejection(world, AdvanceTurn, "Duplicate capital");
    world.Nations.clear();
    expectRejection(world, AdvanceTurn, "Empty roster");
}
}

int main()
{
    checkTransfers();
    checkTurns();
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
