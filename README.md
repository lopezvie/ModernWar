# ModernWar

A turn-based strategy prototype in C++. The console lets you move funds between nations and settle a turn. The core handles validation, treasury operations and the turn counter independently of the console.

## Try a transfer

Open [ModernWar.sln](ModernWar/ModernWar.sln) in Visual Studio with the v142 C++ toolset, or build from the repository root with GCC.

```sh
g++ -std=c++17 ModernWar/ModernWar/*.cpp -o modernwar-cli
./modernwar-cli
```

Enter these commands in order.

```text
transfer 17 42 5
transfer 17 83 16
end
quit
```

| Action | Turn | Nation 17 | Nation 42 | Nation 83 |
| --- | ---: | ---: | ---: | ---: |
| Starting treasury | 1 | 20 | 10 | 30 |
| Transfer 5 from 17 to 42 | 1 | 15 | 15 | 30 |
| Attempt to spend 16 from 17 | 1 | 15 | 15 | 30 |
| Settle income and expenses | 2 | 19 | 12 | 33 |

The second transfer fails because nation 17 has only 15 available. Neither balance changes. The next turn starts from the last successful transfer.

## How a turn works

1. [NationValidator](ModernWar/ModernWar/NationValidator.cpp) checks each nation, including its starting balance, and rejects duplicate nation and capital IDs.
2. [TreasuryController](ModernWar/ModernWar/TreasuryController.cpp) finds nations by ID. A transfer commits only when both the debit and credit succeed.
3. [Economy](ModernWar/ModernWar/Economy.cpp) applies income and expenses to a working copy of the world. If any nation cannot pay, the original world remains intact.
4. [TurnController](ModernWar/ModernWar/TurnController.cpp) advances the counter after settlement succeeds.

## Run the core tests

The [standalone tests](tests/core_tests.cpp) check both successful updates and failure paths. Each rejection must return an error and preserve the original world, including the turn number and all nation fields.

```sh
src=ModernWar/ModernWar
g++ -std=c++17 -I"$src" tests/core_tests.cpp "$src/Economy.cpp" \
    "$src/NationValidator.cpp" "$src/TreasuryController.cpp" \
    "$src/TurnController.cpp" -o core_tests
./core_tests
```

Expected output on the current core is `17 passed, 0 failed`. The tests have their own entry point and build separately from the console.
