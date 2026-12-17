


#include <array>
#include <iostream>
#include <istream>
#include <string>
#include <sstream>
#include <algorithm>
#include <chrono>
#include "rules.h"
#include "Mcts.h"

#include<memory>

std::unique_ptr<AI21::mcts::NodeTree<QuoridorGameState>> tree;
static constexpr long long MARGIN = 30;
struct Instruction
{
    char c;
    uint8_t x, y;
};


Instruction Received(std::istream& stream)
{
    Instruction i;
    int x = -1, y = -1;

    stream >> i.c >> x >> y;

    i.x = static_cast<uint8_t>(x);
    i.y = static_cast<uint8_t>(y);

    return i;
}

void Send(const Instruction& i)
{
    std::cout << i.c << " " << (int)i.x << " " << (int)i.y << "\n";
    std::cout.flush();
}

Instruction ToInstruction(std::uint64_t move)
{
    Instruction i{};

    if (move < 81)
    {
        i.c = 'P';
        i.x = move % 9;
        i.y = move / 9;
    }
    else if (move >= 100 && move < 164)
    {
        int idx = move - 100;

        i.c = 'H';
        i.x = idx % 8;
        i.y = idx / 8;
    }
    else if (move >= 200 && move < 264)
    {
        int idx = move - 200;

        i.c = 'V';
        i.x = idx % 8;
        i.y = idx / 8;
    }

    return i;
}


Instruction play(KTR::duration::milli_seconds_type<> duration)
{
    std::uint64_t move = tree->PickAction(duration, KTR::duration::milli_seconds_type<>(MARGIN));
    return ToInstruction(move);
}
using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;

void Start(int id,int thread,int budget)
{
    auto prev = clock_type::Now();
    tree = std::make_unique<AI21::mcts::NodeTree<QuoridorGameState>>(thread /*== 1 ? 1 : thread - 1*/, QuoridorGameState{}, 6'700'000, KTR::Random::default_seed_gen_type()());
    if (id == 0)
    {
        KTR::duration::milli_seconds_type<> tPoint = KTR::duration::milli_seconds_type<>(static_cast<KTR::duration::milli_seconds_type<>::rep>(budget));
        auto now = clock_type::Now();
        Send(play(tPoint - KTR::chrono::Function::DurationCast< KTR::duration::milli_seconds_type<>>(now - prev)));
    }
}

std::uint64_t ToGameMove(const Instruction& i)
{
    if (i.c == 'P')
    {
        return i.y * 9 + i.x;
    }

    if (i.c == 'H')
    {
        return 100 + i.y * 8 + i.x;
    }

    if (i.c == 'V')
    {
        return 200 + i.y * 8 + i.x;
    }

    return 0;
}

void enemyMoving(const Instruction& instruction,int budget)
{

    if (instruction.c == 'H' || instruction.c == 'V')
    {
        if (instruction.x > 7) return;
        if (instruction.x < 0) return;
        if (instruction.y > 7) return;
        if (instruction.y < 0) return;
    }
    if (instruction.c == 'P')
    {
        if (instruction.x > 8) return;
        if (instruction.x < 0) return;
        if (instruction.y > 8) return;
        if (instruction.y < 0) return;
    }

    std::uint64_t move =
        ToGameMove(instruction);
    auto t2 = tree->UpdateTree<KTR::duration::milli_seconds_type<>>(move);
    KTR::duration::milli_seconds_type<> tPoint = KTR::duration::milli_seconds_type<>(static_cast<KTR::duration::milli_seconds_type<>::rep>(budget));
    Send(play(tPoint - t2));
}


int main()
{

    std::string line;
    int threads = 1;
    int budget = 1000;

    while (std::getline(std::cin, line))
    {
        std::istringstream stream(line);

        std::string command;
        stream >> command;
       
        if (command == "init")
        {
            stream >> threads >> budget;
        }
        else if (command == "start")
        {
            int id;
            stream >> id;

            Start(id, threads,budget);
        }
        else if (command == "move")
        {
            Instruction instruction = Received(stream);

            enemyMoving(instruction,budget);
        }
        if (command == "exit")
            break;
    }

    return 0;
}