#ifndef IGAMESTATE_F
#define IGAMESTATE_F

#pragma once
#include <cstdint>

#include "MCTS/GameState.h"

namespace AI21::mcts
{
	/**
	 * @brief Defines the interface for a game state with a fixed number of players.
	 *
	 * Uses CRTP to associate the interface with its concrete game state type.
	 * Provides virtual functions for player information, move execution,
	 * terminal-state detection, legal move generation, and simulation.
	 *
	 * @tparam playerCount Number of players in the game.
	 * @tparam crtpT Concrete game state type.
	 */
	template<std::uint8_t playerCount,typename crtpT> 
	struct IGameState : AI21::mcts::GameState<crtpT>
	{
		/** @brief Number of players supported by this game state. */
		static constexpr std::uint8_t playerCountV = playerCount;
		/** @brief Virtual destructor for polymorphic destruction. */
		virtual ~IGameState() = default;

		/**
		 * @brief Returns the number of players.
		 * @return The compile-time player count.
		 */
		static constexpr std::uint8_t playerCountImpl()
		{
			return playerCountV;
		}

		/**
		 * @brief Returns the ID of the player whose turn it is.
		 *
		 * Intended to be overridden by the concrete game state.
		 * @return The current player ID.
		 */
		virtual std::uint8_t GetPlayerIdImpl() const
		{
			return 0;
		}


		/**
		 * @brief Returns the result for a given player.
		 *
		 * Intended to be overridden by the concrete game state.
		 * A result of 1.0 represents a win, 0.0 a loss, and 0.5 a draw.
		 *
		 * @param id Player ID whose result is requested.
		 * @return The player's result.
		 */
		virtual float GetPlayerResultImpl(std::uint8_t id) const
		{
			return 0.0f;
		}

		/**
		 * @brief Executes a move without validating it.
		 *
		 * Intended to be overridden by the concrete game state.
		 * The move is assumed to be valid, so this function should be fast.
		 *
		 * @param move Encoded move to execute.
		 */
		virtual void PlayImpl(std::uint64_t move)
		{
			
		}
		/**
		 * @brief Checks whether the game has reached a terminal state.
		 *
		 * Intended to be overridden by the concrete game state.
		 * @return True if the game is over, otherwise false.
		 */
		virtual bool IsTerminalImpl() const
		{
			return  false;
		}
		/**
		 * @brief Generates all legal moves for the current state.
		 *
		 * Intended to be overridden by the concrete game state.
		 * The output vector should be cleared before being populated.
		 *
		 * @param v Vector receiving the legal moves.
		 * @param gen Random generator that can be used to randomize move order.
		 */
		virtual void GetLegalMovesImpl(std::vector<std::uint64_t>& v, KTR::Random::default_bit_gen_type& gen) const
		{
			
		}
		/**
		 * @brief Computes an optional heuristic bonus for a move.
		 *
		 * This function can influence the UCT value of a move.
		 *
		 * @param move Move being evaluated.
		 * @return Heuristic bonus, or zero when no bonus is applied.
		 */
		virtual float UctBonusImpl(std::uint64_t) const
		{
			return 0.0f;
		}
		/**
		 * @brief Performs a quick simulated action.
		 *
		 * Intended to be overridden by the concrete game state.
		 * The implementation can use random choices or heuristics.
		 *
		 * @param g Random generator used during the simulation.
		 */
		virtual void SimulatePlayImpl(KTR::Random::default_bit_gen_type& g)
		{
			
		}
		/**
		 * @brief Performs an optional evaluation of the current state.
		 *
		 * Can be overridden by the concrete game state.
		 */
		virtual void EvaluateImpl()
		{
		}
	};
}


// EXEMPLE 
//struct QuoridorGameState : mcts::IGameState<2, QuoridorGameState>
//{
//	// implements function ...
//};
// EXEMPLE

#endif
