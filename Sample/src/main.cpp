//
//#include <algorithm>
//#include <array>
//#include <iostream>
//#include <limits>
//#include <string>
//#include <vector>
//
//#include "IGameState.h"
//#include "Mcts.h"
//#include "QuoridorGameState.h"
//
//// "e2" = pion ; "e3h" / "e3v" = mur ; "pass"
//static std::string ToText(std::uint64_t m)
//{
//	if (m == Quoridor::kPass) return "pass";
//	if (Quoridor::IsWallMove(m))
//	{
//		const int idx = static_cast<int>(m & 0x3F);
//		return std::string{ char('a' + idx % 8), char('1' + idx / 8), Quoridor::IsVertical(m) ? 'v' : 'h' };
//	}
//	const int cell = static_cast<int>(m);
//	return std::string{ char('a' + cell % 9), char('1' + cell / 9) };
//}
//
//
//int main(int argc, char** argv)
//{
//	int human = 0;
//	std::size_t iterations = 10'000, maxSim = 100'000'000'000;
//	try
//	{
//		if (argc > 1) human = std::stoi(argv[1]);
//		if (argc > 2) iterations = std::stoul(argv[2]);
//		if (argc > 3) maxSim = std::stoul(argv[3]);
//	}
//	catch (const std::exception&)
//	{
//		std::cerr << "usage: quoridor [0|1|-1] [iterations] [maxSim]\n";
//		return 1;
//	}
//
//	Quoridor state;
//	mcts::NodeTree<Quoridor> tree(state, 6'900'000,KTR::Random::default_seed_gen_type()());
//	std::vector<std::uint64_t> moves;
//	std::cout << "SIZEEEE" << sizeof(tree);
//	std::cout << "Coups : e2 (pion), e3h ou e3v (mur, a1..h8), pass, q (quitter)\n"
//		<< "X (joueur 0) vise la ligne 9, O (joueur 1) vise la ligne 1.\n\n";
//	KTR::Random::default_bit_gen_type gen;
//	for (int ply = 0; !state.IsTerminal(); ++ply)
//	{
//		if (ply >= 400) { std::cout << "Limite de 400 coups : nulle.\n"; return 0; }
//		state.Print();
//		state.GetLegalMoves(moves,gen);
//		const int player = state.GetPlayerId();
//		std::uint64_t move = 0;
//
//		if (player == human)
//		{
//			std::cout << "Pion possible :";
//			for (auto m : moves)
//				if (!Quoridor::IsWallMove(m)) std::cout << ' ' << ToText(m);
//			std::cout << '\n';
//			for (;;)
//			{
//				std::cout << (player == 0 ? "X" : "O") << " > " << std::flush;
//				std::string in;
//				if (!(std::cin >> in) || in == "q") return 0;
//				const auto it = std::find_if(moves.begin(), moves.end(),
//					[&](std::uint64_t m) { return ToText(m) == in; });
//				if (it != moves.end()) { move = *it; break; }
//				std::cout << "Coup illegal.\n";
//			}
//			tree.UpdateTree(move);          // synchronise l'arbre avec le coup humain
//		}
//		else
//		{
//			move = tree.PickAction(iterations, maxSim);   // avance deja l'arbre
//			if (std::find(moves.begin(), moves.end(), move) == moves.end())
//			{
//				std::cerr << "Erreur : le MCTS n'a pas renvoye un coup legal.\n";
//				return 1;
//			}
//			std::cout << "IA (" << (player == 0 ? "X" : "O") << ") joue " << ToText(move) << "\n\n";
//		}
//		state.Play(move);
//	}
//
//
//
//
//	state.Print();
//	std::cout << "Victoire de " << (state.Winner() == 0 ? "X" : "O") << " !\n";
//}
//
#include <iostream>
#include <istream>
#include <string>
#include <sstream>
#include "rules.h"


QuoridorGameState game;
uint8_t mypos, enemypos;

struct Instruction
{
    char c;
    uint8_t x, y;
};


Instruction Received(std::istream& stream)
{
    Instruction i;
    int x, y;

    stream >> i.c >> x >> y;

    i.x = static_cast<uint8_t>(x);
    i.y = static_cast<uint8_t>(y);

    return i;
}

void Send(const Instruction& i)
{
    std::cout << i.c << " " << (int)i.x << " " << (int)i.y << "\n";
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

    std::uint64_t move = moves[0];

    game.Play(move);

    return ToInstruction(move);
}

void Start(int id)
{
    game = QuoridorGameState();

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
    std::uint64_t move =
        ToGameMove(instruction);

    game.Play(move);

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
