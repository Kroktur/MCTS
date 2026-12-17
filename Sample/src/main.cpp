////
//#include <algorithm>
//#include <array>
//#include <iostream>
//#include <limits>
//#include <string>
//#include <vector>
//
//#include "igamestate.h"
//#include "mcts.h"
//#include "quoridorgamestate.h"
//
//// "e2" = pion ; "e3h" / "e3v" = mur ; "pass"
//static std::string totext(std::uint64_t m)
//{
//    if (m == quoridor::kpass) return "pass";
//    if (quoridor::iswallmove(m))
//    {
//        const int idx = static_cast<int>(m & 0x3f);
//        return std::string{ char('a' + idx % 8), char('1' + idx / 8), quoridor::isvertical(m) ? 'v' : 'h' };
//    }
//    const int cell = static_cast<int>(m);
//    return std::string{ char('a' + cell % 9), char('1' + cell / 9) };
//}
//
//
//int main(int argc, char** argv)
//{
//    int human = 0;
//    std::size_t iterations = 15'000, maxsim = 1'000;
//    try
//    {
//        if (argc > 1) human = std::stoi(argv[1]);
//        if (argc > 2) iterations = std::stoul(argv[2]);
//        if (argc > 3) maxsim = std::stoul(argv[3]);
//    }
//    catch (const std::exception&)
//    {
//        std::cerr << "usage: quoridor [0|1|-1] [iterations] [maxsim]\n";
//        return 1;
//    }
//
//    quoridor state;
//    mcts::nodetree<quoridor> tree(std::thread::hardware_concurrency() - 1, state, 6'900'000, ktr::random::default_seed_gen_type()());
//    std::vector<std::uint64_t> moves;
//    std::cout << "sizeeee" << sizeof(tree);
//    std::cout << "coups : e2 (pion), e3h ou e3v (mur, a1..h8), pass, q (quitter)\n"
//        << "x (joueur 0) vise la ligne 9, o (joueur 1) vise la ligne 1.\n\n";
//    ktr::random::default_bit_gen_type gen;
//    for (int ply = 0; !state.isterminal(); ++ply)
//    {
//        if (ply >= 400) { std::cout << "limite de 400 coups : nulle.\n"; return 0; }
//        state.print();
//        state.getlegalmoves(moves, gen);
//        const int player = state.getplayerid();
//        std::uint64_t move = 0;
//
//        if (player == human)
//        {
//            std::cout << "pion possible :";
//            for (auto m : moves)
//                if (!quoridor::iswallmove(m)) std::cout << ' ' << totext(m);
//            std::cout << '\n';
//            for (;;)
//            {
//                std::cout << (player == 0 ? "x" : "o") << " > " << std::flush;
//                std::string in;
//                if (!(std::cin >> in) || in == "q") return 0;
//                const auto it = std::find_if(moves.begin(), moves.end(),
//                    [&](std::uint64_t m) { return totext(m) == in; });
//                if (it != moves.end()) { move = *it; break; }
//                std::cout << "coup illegal.\n";
//            }
//            tree.updatetree(move);          // synchronise l'arbre avec le coup humain
//        }
//        else
//        {
//            using clock_type = ktr::chrono::clock<ktr::chrono::native_clock_type::high_resolution>;
//
//            auto t0 = clock_type::now();
//            static constexpr float times = 2.0f;
//            move = tree.pickaction(ktr::duration::seconds_type<float>(times), maxsim);
//            auto t1 = clock_type::now();
//            float sec = ktr::chrono::function::durationcast<ktr::duration::seconds_type<float>>(t1 - t0).count();
//            if (sec - times >= 0.005f)
//            {
//                throw;
//                int toto = 5;
//                ++toto;
//            }
//            if (std::find(moves.begin(), moves.end(), move) == moves.end())
//            {
//                std::cerr << "erreur : le mcts n'a pas renvoye un coup legal.\n";
//                return 1;
//            }
//            std::cout << "ia (" << (player == 0 ? "x" : "o") << ") joue " << totext(move) << "\n\n";
//        }
//        state.play(move);
//    }
//
//
//
//
//    state.print();
//    std::cout << "victoire de " << (state.winner() == 0 ? "x" : "o") << " !\n";
//}

//#include <algorithm>
//#include <array>
//#include <iostream>
//#include <istream>
//#include <string>
//#include <sstream>
//#include <algorithm>
//#include <chrono>
//#include "rules.h"
//#include "Mcts.h"
//
//
//
//std::unique_ptr<mcts::NodeTree<QuoridorGameState>> tree;
//QuoridorGameState game;
//int iterations = 10000;
//
//struct Instruction
//{
//    char c;
//    uint8_t x, y;
//};
//
//
//Instruction Received(std::istream& stream)
//{
//    Instruction i;
//    int x = -1, y = -1;
//
//    stream >> i.c >> x >> y;
//
//    i.x = static_cast<uint8_t>(x);
//    i.y = static_cast<uint8_t>(y);
//
//    return i;
//}
//
//void Send(const Instruction& i)
//{
//    std::cout << i.c << " " << (int)i.x << " " << (int)i.y << "\n";
//    std::cout.flush();
//}
//
//Instruction ToInstruction(std::uint64_t move)
//{
//	Instruction i{};
//
//}
//
//int main(int argc, char** argv)
//{
//	int human = 0;
//	std::size_t iterations =15'000, maxSim = 1'000	;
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
//	QuoridorGameState state;
//	mcts::NodeTree<QuoridorGameState> tree(std::thread::hardware_concurrency() - 1,state, 6'900'000,KTR::Random::default_seed_gen_type()());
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
//			using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
//
//			auto t0 = clock_type::Now();
//			static constexpr float timeS = 2.0f;
//			move = tree.PickAction(KTR::duration::seconds_type<float>(timeS), maxSim);
//			auto t1 = clock_type::Now();
//			float sec = KTR::chrono::Function::DurationCast<KTR::duration::seconds_type<float>>(t1 - t0).count();
//			if (sec - timeS >= 0.005f)
//			{
//				throw;
//				int toto = 5;
//				++toto;
//			}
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

    //using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
    //auto t0 = clock_type::Now();
    static constexpr float timeS = 1.0f;
    std::uint64_t move = tree->PickAction(KTR::duration::seconds_type<float>(timeS), 10);
    //auto t1 = clock_type::Now();
    //float sec = KTR::chrono::Function::DurationCast<KTR::duration::seconds_type<float>>(t1 - t0).count();

    game.Play(move);
    return ToInstruction(move);
}


void Start(int id)
{
    game = QuoridorGameState();
    tree = std::make_unique<mcts::NodeTree<QuoridorGameState>>(std::thread::hardware_concurrency() - 1, game, 1000000, KTR::Random::default_seed_gen_type()());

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