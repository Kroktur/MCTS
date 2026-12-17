#ifndef IGAMESTATE_F
#define IGAMESTATE_F

#pragma once
#include <cstdint>

#include "GameState.h"

namespace AI21::mcts
{
	template<std::uint8_t playerCount,typename crtpT> 
	struct IGameState : AI21::mcts::GameState<crtpT>
	{
		static constexpr std::uint8_t playerCountV = playerCount;
		virtual ~IGameState() = default;

		static constexpr std::uint8_t playerCountImpl()
		{
			return playerCountV;
		}

		// function must be overridden
		// return the player ID for the current state
		virtual std::uint8_t GetPlayerIdImpl() const
		{
			return 0;
		}

		// function must be overridden
		// returns the result for a given level: 1.0 for a win, 0.0 for a loss, 0.5 for a draw
		virtual float GetPlayerResultImpl(std::uint8_t id) const
		{
			return 0.0f;
		}
		// function must be overridden
		// plays a supposedly valid move without checking(must be quick)
		virtual void PlayImpl(std::uint64_t move)
		{
			
		}
		// function must be overridden
		// returns true if in a terminal state (immediate defeat, victory, or draw)
		virtual bool IsTerminalImpl() const
		{
			return  false;
		}
		// function must be overridden
		// Clear the vector, then populate it with all possible moves (it is best to randomize the order of the moves using the generator)
		virtual void GetLegalMovesImpl(std::vector<std::uint64_t>& v, KTR::Random::default_bit_gen_type& gen) const
		{
			
		}
		// This function is optional and useful for heuristics
		// it allows for adding a bonus value to the UCT value for a "good move"
		virtual float UctBonusImpl(std::uint64_t) const
		{
			return 0.0f;
		}
		// function must be overridden
		// quickly simulate an action using a random generator or heuristics
		virtual void SimulatePlayImpl(KTR::Random::default_bit_gen_type& g)
		{
			
		}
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
