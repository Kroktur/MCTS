#pragma once
#include <bitset>
#include <vector>
#include <cmath>
#include "Quoridor/BFS.h"
#include "MCTS/IGameState.h"
#include <algorithm>


namespace AI21::Quoridor
{
	/**
	 * @brief Represents the state of a Quoridor game.
	 *
	 * Implements the game-state interface required by the MCTS framework
	 * for a two-player game. Provides move generation, legality checks,
	 * game simulation, and player-result evaluation.
	 */
	struct QuoridorGameState : public AI21::mcts::IGameState<2, QuoridorGameState>
	{
		/**
		 * @brief Thread-local buffer used to store generated moves.
		 *
		 * Each thread has its own instance to avoid sharing this temporary
		 * move storage between concurrent game simulations.
		 */
		thread_local static std::vector<std::uint64_t> coups;
		/**
		 * @brief Thread-local buffer used to store a path.
		 *
		 * Each thread maintains its own path buffer for path-related
		 * computations.
		 */
		thread_local static std::vector<uint8_t> path;


	public:
		/**
		 * @brief Returns the number of players in the game.
		 *
		 * @return The fixed player count, which is two.
		 */
		static constexpr std::uint8_t playerCountImpl()
		{
			return 2;
		}
		/**
		 * @brief Returns the identifier of the player whose turn it is.
		 *
		 * @return The current player identifier.
		 */
		std::uint8_t GetPlayerIdImpl() const override;
		/**
		 * @brief Checks whether the game has reached a terminal state.
		 *
		 * @return True if the game is over, false otherwise.
		 */
		bool IsTerminalImpl() const override;
		/**
		 * @brief Evaluates the result of the game for a given player.
		 *
		 * @param id Identifier of the player to evaluate.
		 * @return The result associated with that player.
		 */
		float GetPlayerResultImpl(std::uint8_t id) const override;
		/**
		 * @brief Generates the possible pawn moves.
		 *
		 * @param v Vector receiving the generated pawn moves.
		 */
		void GetPawnMoves(std::vector<std::uint64_t>& v) const;
		/**
		 * @brief Applies a move to the current game state.
		 *
		 * @param move Encoded move to execute.
		 */
		void PlayImpl(std::uint64_t move) override;
		/**
		 * @brief Generates all legal moves for the current game state.
		 *
		 * @param v Vector receiving the generated legal moves.
		 * @param gen Random number generator used during move generation.
		 */
		void GetLegalMovesImpl(std::vector<std::uint64_t>& v, KTR::Random::default_bit_gen_type& gen) const override;
		/**
		 * @brief Performs a simulated move during a game rollout.
		 *
		 * @param g Random number generator used to select the move.
		 */
		void SimulatePlayImpl(KTR::Random::default_bit_gen_type& g) override;
		/**
		 * @brief Computes the UCT bonus associated with a move.
		 *
		 * @param move Encoded move to evaluate.
		 * @return The exploration bonus for the specified move.
		 */
		float UctBonusImpl(std::uint64_t move) const override;
	public:
		/**
		 * @brief Returns the winner of the game.
		 *
		 * @return Identifier of the winning player.
		 */
		int Winner() const;
		/**
		 * @brief Checks whether a horizontal wall can fit at a given position.
		 *
		 * @param i Encoded wall position.
		 * @return True if the wall fits within the board boundaries.
		 */
		bool FitsHorizontalWall(uint64_t i) const;
		/**
		 * @brief Checks whether a horizontal wall placement is legal.
		 *
		 * @param i Encoded wall position.
		 * @return True if the wall placement is legal.
		 */
		bool IsLegalHorizontalWall(uint64_t i) const;
		/**
		 * @brief Checks whether a vertical wall can fit at a given position.
		 *
		 * @param i Encoded wall position.
		 * @return True if the wall fits within the board boundaries.
		 */
		bool FitsVerticalWall(uint64_t i) const;
		/**
		 * @brief Checks whether a vertical wall placement is legal.
		 *
		 * @param i Encoded wall position.
		 * @return True if the wall placement is legal.
		 */
		bool IsLegalVerticalWall(uint64_t i) const;
		/**
		 * @brief Marks wall positions that would cut a player's path.
		 *
		 * @param player Identifier of the player whose path is evaluated.
		 * @param cutH Bitset receiving horizontal wall positions that cut the path.
		 * @param cutV Bitset receiving vertical wall positions that cut the path.
		 */
		void MarkPathCuts(uint8_t player, std::bitset<64>& cutH, std::bitset<64>& cutV) const;
		/**
		 * @brief Checks whether a player still has a path to their goal.
		 *
		 * @param player Identifier of the player to evaluate.
		 * @return True if a path to the goal exists.
		 */
		bool PlayerPath(uint8_t player) const;

		/** @brief Pawn positions for both players. */
		uint8_t m_pawn[2] = { 4, 76 };
		/** @brief Number of walls remaining for each player. */
		uint8_t m_wallsLeft[2] = { 10, 10 };
		/** @brief Identifier of the player whose turn it is. */
		uint8_t m_current = 0;


		/** @brief Bitset representing the positions of horizontal walls. */
		std::bitset<64> m_hWalls;
		/** @brief Bitset representing the positions of vertical walls. */
		std::bitset<64> m_vWalls;
	};

	/** @brief Defines the thread-local path buffer for Quoridor game states. */
	inline thread_local std::vector<std::uint8_t> QuoridorGameState::path = {};
	/** @brief Defines the thread-local move buffer for Quoridor game states. */
	inline thread_local std::vector<std::uint64_t> QuoridorGameState::coups = {};
}
