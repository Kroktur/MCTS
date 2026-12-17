//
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
	std::size_t iterations =15'000, maxSim = 1'000	;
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
	AI21::mcts::NodeTree<Quoridor> tree(std::thread::hardware_concurrency() - 1,state, 6'900'000,KTR::Random::default_seed_gen_type()());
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
			using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;

			auto t0 = clock_type::Now();
			static constexpr float timeS = 2.0f;
			move = tree.PickAction(KTR::duration::seconds_type<float>(timeS), maxSim);
			auto t1 = clock_type::Now();
			float sec = KTR::chrono::Function::DurationCast<KTR::duration::seconds_type<float>>(t1 - t0).count();
			if (sec - timeS >= 0.005f)
			{
				throw;
				int toto = 5;
				++toto;
			}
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



//#include <algorithm>
//#include <array>
//#include <iostream>
//#include <string>
//#include <vector>
//#include <cstdint>
//#include <exception>
//
//#include "IGameState.h"
//#include "Mcts.h"
//#include "QuoridorGameState.h"
//
//// Coups : a1..c3 ; q = quitter
//static std::string ToText(std::uint64_t move)
//{
//    const int cell = static_cast<int>(move);
//
//    if (cell < 0 || cell >= 9)
//        return "?";
//
//    return std::string{
//        char('a' + cell % 3),
//        char('1' + cell / 3)
//    };
//}
//
//static void PrintBoard(const TicTacToeGameState& state)
//{
//    const auto& board = state.GetBoard();
//
//    std::cout << "\n    a   b   c\n";
//
//    for (int row = 0; row < 3; ++row)
//    {
//        std::cout << ' ' << row + 1 << "  ";
//
//        for (int col = 0; col < 3; ++col)
//        {
//            const auto cell = board[row * 3 + col];
//
//            char symbol = ' ';
//
//            if (cell == 0)
//                symbol = 'X';
//            else if (cell == 1)
//                symbol = 'O';
//
//            std::cout << symbol;
//
//            if (col < 2)
//                std::cout << " | ";
//        }
//
//        std::cout << '\n';
//
//        if (row < 2)
//            std::cout << "   ---+---+---\n";
//    }
//
//    std::cout << '\n';
//}
//
//int main(int argc, char** argv)
//{
//    // 0 = humain X
//    // 1 = humain O
//    // -1 = IA contre IA
//    int human = 0;
//
//    std::size_t iterations = 10'000;
//    std::size_t maxSim = 100;
//
//    try
//    {
//        if (argc > 1)
//            human = std::stoi(argv[1]);
//
//        if (argc > 2)
//            iterations = std::stoul(argv[2]);
//
//        if (argc > 3)
//            maxSim = std::stoul(argv[3]);
//
//        if (human < -1 || human > 1)
//            throw std::invalid_argument("invalid human player");
//    }
//    catch (const std::exception&)
//    {
//        std::cerr
//            << "usage: tictactoe [0|1|-1] [iterations] [maxSim]\n";
//        return 1;
//    }
//
//    TicTacToeGameState state;
//
//    mcts::NodeTree<TicTacToeGameState> tree(
//        state,
//        100'000,
//        KTR::Random::default_seed_gen_type()());
//
//    std::vector<std::uint64_t> moves;
//    KTR::Random::default_bit_gen_type gen;
//
//    std::cout
//        << "Morpion : humain contre MCTS\n"
//        << "Joueur 0 = X, joueur 1 = O\n"
//        << "Coups : a1..c3 ; q = quitter\n"
//        << "Exemple : b2 = case centrale\n\n";
//
//    for (int ply = 0; !state.IsTerminal(); ++ply)
//    {
//        if (ply >= 9)
//        {
//            std::cout << "Limite de 9 coups : nulle.\n";
//            return 0;
//        }
//
//        PrintBoard(state);
//
//        state.GetLegalMoves(moves, gen);
//
//        const int player = state.GetPlayerId();
//        std::uint64_t move = mcts::GameStateInfo::invalidMove;
//
//        if (player == human)
//        {
//            std::cout << "Coups possibles :";
//
//            for (auto m : moves)
//                std::cout << ' ' << ToText(m);
//
//            std::cout << '\n';
//
//            for (;;)
//            {
//                std::cout
//                    << (player == 0 ? "X" : "O")
//                    << " > "
//                    << std::flush;
//
//                std::string input;
//
//                if (!(std::cin >> input) || input == "q")
//                    return 0;
//
//                const auto it = std::find_if(
//                    moves.begin(),
//                    moves.end(),
//                    [&](std::uint64_t m)
//                    {
//                        return ToText(m) == input;
//                    });
//
//                if (it != moves.end())
//                {
//                    move = *it;
//                    break;
//                }
//
//                std::cout << "Coup illegal.\n";
//            }
//
//            // Synchronise l'arbre avec le coup humain.
//            tree.UpdateTree(move);
//        }
//        else
//        {
//            move = tree.PickAction(iterations, maxSim);
//
//            if (std::find(moves.begin(), moves.end(), move)
//                == moves.end())
//            {
//                std::cerr
//                    << "Erreur : le MCTS n'a pas renvoye "
//                    << "un coup legal.\n";
//                return 1;
//            }
//
//            std::cout
//                << "IA (" << (player == 0 ? "X" : "O")
//                << ") joue " << ToText(move) << "\n\n";
//        }
//
//        state.Play(move);
//    }
//
//    PrintBoard(state);
//
//    const float result = state.GetPlayerResult(0);
//
//    if (result == 0.5f)
//    {
//        std::cout << "Match nul !\n";
//    }
//    else
//    {
//        const int winner = result == 1.0f ? 0 : 1;
//
//        std::cout
//            << "Victoire de "
//            << (winner == 0 ? "X" : "O")
//            << " !\n";
//    }
//
//    return 0;
//}


//#include <cstddef>
//#include <algorithm>
//#include <cctype>
//#include <cstdint>
//#include <exception>
//#include <iostream>
//#include <string>
//#include <vector>
//
//#include "IGameState.h"
//#include "Mcts.h"
//#include "QuoridorGameState.h"
//
//static std::string ToText(std::uint64_t move)
//{
//    if (move >= 7)
//        return "?";
//
//    return std::string{
//        char('a' + static_cast<int>(move))
//    };
//}
//
//static void PrintBoard(const ConnectFourGameState& state)
//{
//    const auto& board = state.GetBoard();
//
//    std::cout << "\n";
//
//    for (int row = 5; row >= 0; --row)
//    {
//        std::cout << row + 1 << "  ";
//
//        for (int col = 0; col < 7; ++col)
//        {
//            const auto cell = board[row * 7 + col];
//
//            char symbol = '.';
//
//            if (cell == 0)
//                symbol = 'X';
//            else if (cell == 1)
//                symbol = 'O';
//
//            std::cout << symbol << ' ';
//        }
//
//        std::cout << '\n';
//    }
//
//    std::cout << "   a b c d e f g\n\n";
//}
//
//int main(int argc, char** argv)
//{
//    // 0 = humain X
//    // 1 = humain O
//    // -1 = IA contre IA
//    int human = 0;
//
//    std::size_t iterations = 10'000;
//    std::size_t maxSim = 100'000'000;
//
//    try
//    {
//        if (argc > 1)
//            human = std::stoi(argv[1]);
//
//        if (argc > 2)
//            iterations = std::stoul(argv[2]);
//
//        if (argc > 3)
//            maxSim = std::stoul(argv[3]);
//
//        if (human < -1 || human > 1)
//            throw std::invalid_argument("invalid human player");
//    }
//    catch (const std::exception&)
//    {
//        std::cerr
//            << "usage: connectfour [0|1|-1] [iterations] [maxSim]\n";
//
//        return 1;
//    }
//
//    ConnectFourGameState state;
//
//    mcts::NodeTree<ConnectFourGameState> tree(
//        state,
//        500'000,
//        KTR::Random::default_seed_gen_type()());
//
//    std::vector<std::uint64_t> moves;
//    KTR::Random::default_bit_gen_type gen;
//
//    std::cout
//        << "Puissance 4 - MCTS\n"
//        << "X = joueur 0, O = joueur 1\n"
//        << "Choisis une colonne de a a g.\n"
//        << "q = quitter\n\n";
//
//    while (!state.IsTerminal())
//    {
//        PrintBoard(state);
//
//        state.GetLegalMoves(moves, gen);
//
//        const int player = state.GetPlayerId();
//
//        std::uint64_t move = mcts::GameStateInfo::invalidMove;
//
//        if (player == human)
//        {
//            std::cout << "Colonnes possibles :";
//
//            for (auto m : moves)
//                std::cout << ' ' << ToText(m);
//
//            std::cout << '\n';
//
//            for (;;)
//            {
//                std::cout
//                    << (player == 0 ? "X" : "O")
//                    << " > "
//                    << std::flush;
//
//                std::string input;
//
//                if (!(std::cin >> input) || input == "q")
//                    return 0;
//
//                std::transform(
//                    input.begin(),
//                    input.end(),
//                    input.begin(),
//                    [](unsigned char c)
//                    {
//                        return static_cast<char>(std::tolower(c));
//                    });
//
//                const auto it = std::find_if(
//                    moves.begin(),
//                    moves.end(),
//                    [&](std::uint64_t m)
//                    {
//                        return ToText(m) == input;
//                    });
//
//                if (it != moves.end())
//                {
//                    move = *it;
//                    break;
//                }
//
//                std::cout << "Coup illegal ou colonne pleine.\n";
//            }
//
//            // Synchronise l'arbre avec le coup humain
//            tree.UpdateTree(move);
//        }
//        else
//        {
//            move = tree.PickAction(iterations, maxSim);
//
//            if (std::find(moves.begin(), moves.end(), move)
//                == moves.end())
//            {
//                std::cerr
//                    << "Erreur : le MCTS n'a pas renvoye "
//                    << "un coup legal.\n";
//
//                return 1;
//            }
//
//            std::cout
//                << "IA (" << (player == 0 ? "X" : "O")
//                << ") joue " << ToText(move)
//                << "\n\n";
//        }
//
//        state.Play(move);
//    }
//
//    PrintBoard(state);
//
//    const auto winner = state.GetWinner();
//
//    if (winner == mcts::GameStateInfo::invalidPlayerId)
//    {
//        std::cout << "Match nul !\n";
//    }
//    else
//    {
//        std::cout
//            << "Victoire de "
//            << (winner == 0 ? "X" : "O")
//            << " !\n";
//    }
//
//    return 0;
//}
