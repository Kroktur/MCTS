#include <array>
#include <iostream>
#include <istream>
#include <string>
#include <sstream>
#include <algorithm>
#include <chrono>
#include "rules.h"
#include "Mcts.h"



std::unique_ptr<mcts::NodeTree<QuoridorGameState>> tree;
QuoridorGameState game;
int iterations = 10000;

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


Instruction play()
{
    std::vector<std::uint64_t> moves;

    KTR::Random::default_bit_gen_type gen;

    game.GetLegalMoves(moves, gen);

    if (moves.empty())
    {
        return { 'P', 4, 4 };
    }
    uint8_t moi = game.m_current;
    uint8_t adv = 1 - moi;
    uint8_t goalMoi = (moi == 0) ? 8 : 0;
    uint8_t goalAdv = (adv == 0) ? 8 : 0;
    int dMoi = distanceToGoal(game.m_pawn[moi], goalMoi, game.m_hWalls, game.m_vWalls);
    int dAdv = distanceToGoal(game.m_pawn[adv], goalAdv, game.m_hWalls, game.m_vWalls);

    std::vector<std::uint64_t> pions;
    game.GetPawnMoves(pions);

    if (game.m_wallsLeft[adv] == 0 && (dMoi <= dAdv || game.m_wallsLeft[moi] == 0) && !pions.empty())
    {
        uint8_t dist[81];
        distanceMap(goalMoi, game.m_hWalls, game.m_vWalls, dist);

        std::uint64_t meilleur = pions[0];
        for (auto c : pions)
        {
            if (dist[c] < dist[meilleur])
            {
                meilleur = c;
            }
        }

        game.Play(meilleur);
        tree->UpdateTree(meilleur);
        return ToInstruction(meilleur);
    }
    auto debut = std::chrono::steady_clock::now();
    std::uint64_t move = tree->PickAction(iterations, 10);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - debut).count();

    iterations = std::clamp(static_cast<int>(iterations * std::clamp(400.0 / std::max(ms, 1.0), 0.5, 1.5)), 500, 50000);

    game.Play(move);
    return ToInstruction(move);
}


void Start(int id)
{
    game = QuoridorGameState();
    tree = std::make_unique<mcts::NodeTree<QuoridorGameState>>(game, 1000000, KTR::Random::default_seed_gen_type()());

    if (id == 0)
    {
        Send(play());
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

void enemyMoving(const Instruction& instruction)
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

    game.Play(move);
    tree->UpdateTree(move);

    Send(play());
}


int main()
{

    std::string line;

    while (std::getline(std::cin, line))
    {
        std::istringstream stream(line);

        std::string command;
        stream >> command;

        if (command == "init")
        {
            int threads;
            int budget;

            stream >> threads >> budget;
        }
        else if (command == "start")
        {
            int id;
            stream >> id;

            Start(id);
        }
        else if (command == "move")
        {
            Instruction instruction = Received(stream);

            enemyMoving(instruction);
        }
    }

    return 0;
}