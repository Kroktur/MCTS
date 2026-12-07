
#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "IGameState.h"
#include "Mcts.h"
#include "QuoridorGameState.h"

// "e2" = pion ; "e3h" / "e3v" = mur ; "pass"
static std::string ToText(std::uint64_t m)
{
	if (m == Quoridor::kPass) return "pass";
	if (Quoridor::IsWallMove(m))
	{
		const int idx = static_cast<int>(m & 0x3F);
		return std::string{ char('a' + idx % 8), char('1' + idx / 8), Quoridor::IsVertical(m) ? 'v' : 'h' };
	}
	const int cell = static_cast<int>(m);
	return std::string{ char('a' + cell % 9), char('1' + cell / 9) };
}


int main(int argc, char** argv)
{
	int human = 0;
	std::size_t iterations = 10'000, maxSim = 100'000'000'000;
	try
	{
		if (argc > 1) human = std::stoi(argv[1]);
		if (argc > 2) iterations = std::stoul(argv[2]);
		if (argc > 3) maxSim = std::stoul(argv[3]);
	}
	catch (const std::exception&)
	{
		std::cerr << "usage: quoridor [0|1|-1] [iterations] [maxSim]\n";
		return 1;
	}

	Quoridor state;
	mcts::NodeTree<Quoridor> tree(state, 6'900'000,KTR::Random::default_seed_gen_type()());
	std::vector<std::uint64_t> moves;
	std::cout << "SIZEEEE" << sizeof(tree);
	std::cout << "Coups : e2 (pion), e3h ou e3v (mur, a1..h8), pass, q (quitter)\n"
		<< "X (joueur 0) vise la ligne 9, O (joueur 1) vise la ligne 1.\n\n";
	KTR::Random::default_bit_gen_type gen;
	for (int ply = 0; !state.IsTerminal(); ++ply)
	{
		if (ply >= 400) { std::cout << "Limite de 400 coups : nulle.\n"; return 0; }
		state.Print();
		state.GetLegalMoves(moves,gen);
		const int player = state.GetPlayerId();
		std::uint64_t move = 0;

		if (player == human)
		{
			std::cout << "Pion possible :";
			for (auto m : moves)
				if (!Quoridor::IsWallMove(m)) std::cout << ' ' << ToText(m);
			std::cout << '\n';
			for (;;)
			{
				std::cout << (player == 0 ? "X" : "O") << " > " << std::flush;
				std::string in;
				if (!(std::cin >> in) || in == "q") return 0;
				const auto it = std::find_if(moves.begin(), moves.end(),
					[&](std::uint64_t m) { return ToText(m) == in; });
				if (it != moves.end()) { move = *it; break; }
				std::cout << "Coup illegal.\n";
			}
			tree.UpdateTree(move);          // synchronise l'arbre avec le coup humain
		}
		else
		{
			move = tree.PickAction(iterations, maxSim);   // avance deja l'arbre
			if (std::find(moves.begin(), moves.end(), move) == moves.end())
			{
				std::cerr << "Erreur : le MCTS n'a pas renvoye un coup legal.\n";
				return 1;
			}
			std::cout << "IA (" << (player == 0 ? "X" : "O") << ") joue " << ToText(move) << "\n\n";
		}
		state.Play(move);
	}




	state.Print();
	std::cout << "Victoire de " << (state.Winner() == 0 ? "X" : "O") << " !\n";
}