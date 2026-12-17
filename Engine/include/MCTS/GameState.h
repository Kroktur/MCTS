#ifndef GAMESTATE_F
#define GAMESTATE_F

#pragma once
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>
#include <KTR/Tools/KTR_Random.h>
#include <KTR/Meta/KTR_MetaTools.h>

//Don't ask yourself why, I'm just crazy.
namespace AI21::mcts
{
	/**
	 * @brief Defines the common types and sentinel values used by game states.
	 *
	 * Centralizes the types shared by the MCTS implementation, including
	 * player identifiers, evaluation values, and encoded moves.
	 */
	struct GameStateInfo
	{
		/** @brief Type used to identify a player. */
		using player_id_t = std::uint8_t;
		/** @brief Sentinel value representing an invalid player identifier. */
		static constexpr player_id_t invalidPlayerId = std::numeric_limits<player_id_t>::max();
		/** @brief Floating-point type used for game evaluations. */
		using ft_type = float;
		/** @brief Sentinel value representing an invalid evaluation. */
		static constexpr ft_type invalidFt = std::numeric_limits<ft_type>::infinity();
		/** @brief Type used to encode a game move. */
		using move_t = std::uint64_t;
		/** @brief Sentinel value representing an invalid move. */
		static constexpr move_t invalidMove = std::numeric_limits<move_t>::max();

	};
}

/**
 * @brief Generates compile-time traits for detecting game-state member functions.
 *
 * These traits are used by GameState to determine which operations are
 * implemented by the concrete CRTP type.
 */
KTR_DEFINE_HAS_FUNCTION_NAME(GetPlayerIdImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(GetPlayerResultImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(PlayImpl);
KTR_DEFINE_HAS_FUNCTION_STATIC_NAME(playerCountImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(IsTerminalImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(GetLegalMovesImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(SimulatePlayImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(UctBonusImpl);
KTR_DEFINE_HAS_FUNCTION_NAME(EvaluateImpl);

namespace AI21::mcts
{
	/**
	 * @brief CRTP base class providing a uniform interface to game states.
	 *
	 * Detects the operations implemented by the derived type and forwards
	 * calls to them when available. This allows game implementations to
	 * provide only the operations they support.
	 *
	 * @tparam crtpT Concrete game-state type deriving from this class.
	 */
	template<typename crtpT>
	struct GameState
	{
		/** @brief Type of the concrete CRTP game-state implementation. */
		using crtp_type = crtpT;
		/** @brief Shared game-state type and sentinel definitions. */
		using info_t = GameStateInfo;

		/**
		 * @brief Returns the number of players supported by the game.
		 *
		 * Calls the derived type's static playerCountImpl() when available.
		 *
		 * @return Number of players, or invalidPlayerId if not provided.
		 */
		[[nodiscard]] static constexpr info_t::player_id_t GetPlayerCount() {
			if constexpr (has_function_static_playerCountImpl_v<crtp_type, std::uint8_t>)
				return crtp_type::playerCountImpl();
			return info_t::invalidPlayerId;
		}
		/**
		 * @brief Returns the identifier of the current player.
		 *
		 * @return Current player ID, or invalidPlayerId if the operation
		 *         is not implemented by the derived type.
		 */
		[[nodiscard]] info_t::player_id_t GetPlayerId() const
		{
			if constexpr (has_function_GetPlayerIdImpl_v<const crtp_type, std::uint8_t>)
				return static_cast<const crtp_type*>(this)->GetPlayerIdImpl();
			return info_t::invalidPlayerId;
		}

		/**
		 * @brief Returns the result associated with a player.
		 *
		 * @param id Identifier of the player whose result is requested.
		 * @return Player result, or invalidFt if the operation is unavailable.
		 */
		[[nodiscard]] info_t::ft_type GetPlayerResult(info_t::player_id_t id) const
		{
			if constexpr (has_function_GetPlayerResultImpl_v<const crtp_type, info_t::ft_type, std::uint8_t>)
				return static_cast<const crtp_type*>(this)->GetPlayerResultImpl(id);
			return info_t::invalidFt;
		}
		/**
		 * @brief Executes a move on the current game state.
		 *
		 * @param move Encoded move to execute.
		 */
		void Play(info_t::move_t move)
		{
			if  constexpr (has_function_PlayImpl_v<crtp_type, void, info_t::move_t>)
				static_cast<crtp_type*>(this)->PlayImpl(move);
		}
		/**
		 * @brief Checks whether the current game state is terminal.
		 *
		 * @return True if the state is terminal, or if the operation
		 *         is not implemented by the derived type.
		 */
		[[nodiscard]] bool IsTerminal() const
		{
			if constexpr (has_function_IsTerminalImpl_v<const crtp_type, bool>)
				return static_cast<const crtp_type*>(this)->IsTerminalImpl();
			return true;
		}
		/**
		 * @brief Retrieves the legal moves available in the current state.
		 *
		 * @param vector Vector receiving the generated moves.
		 * @param gen Random generator passed to the concrete implementation.
		 */
		void GetLegalMoves(std::vector<info_t::move_t>& vector, KTR::Random::default_bit_gen_type& gen) const
		{
			if constexpr (has_function_GetLegalMovesImpl_v<const crtp_type, void, std::vector<info_t::move_t>&, KTR::Random::default_bit_gen_type&>)
				static_cast<const crtp_type*>(this)->GetLegalMovesImpl(vector, gen);
		}
		/**
		 * @brief Performs a simulated move on the current game state.
		 *
		 * @param gen Random generator used by the simulation.
		 */
		void SimulatePlay(KTR::Random::default_bit_gen_type& gen)
		{
			if constexpr (has_function_SimulatePlayImpl_v<crtp_type, void, KTR::Random::default_bit_gen_type&>)
				static_cast<crtp_type*>(this)->SimulatePlayImpl(gen);
		}
		/**
		 * @brief Returns the heuristic bonus associated with a move.
		 *
		 * @param move Move for which the bonus is requested.
		 * @return Heuristic bonus, or zero if the operation is unavailable.
		 */
		[[nodiscard]] info_t::ft_type UctBonus(info_t::move_t move) const
		{
			if constexpr (has_function_UctBonusImpl_v<const crtp_type, info_t::ft_type, info_t::move_t>)
				return static_cast<const crtp_type*>(this)->UctBonusImpl(move);
			return static_cast<info_t::ft_type>(0);
		}
		/**
		 * @brief Invokes the optional evaluation operation of the derived type.
		 */
		void Evaluate()
		{
			if constexpr (has_function_EvaluateImpl_v<crtp_type, void>)
				 static_cast<crtp_type*>(this)->EvaluateImpl();
		}
	
	};


	/**
	 * @brief Compile-time trait indicating whether a type is a valid game state.
	 *
	 * The primary template considers types invalid by default.
	 *
	 * @tparam T Type being checked.
	 */
	template<typename T>
	struct is_valid_game_state : std::false_type {};
	/**
	 * @brief Specialization accepting types derived from their GameState base.
	 * @tparam T Concrete game-state type.
	 */
	template<typename T> requires(std::is_base_of_v<GameState<T>, T>)
		struct is_valid_game_state<T> : std::true_type {};
	/**
	 * @brief Specialization accepting a GameState instantiation directly.
	 * @tparam T CRTP type associated with the GameState instantiation.
	 */
	template<typename T>
	struct is_valid_game_state<GameState<T>> : std::true_type {};
	/**
	 * @brief Boolean shorthand for is_valid_game_state.
	 * @tparam T Type being checked.
	 */
	template<typename T>
	static constexpr bool is_valid_game_state_v = is_valid_game_state<T>::value;

	/**
	 * @brief Concept requiring a type to satisfy the valid game-state trait.
	 */
	template<typename T>
	concept ValidGameStateT = is_valid_game_state_v<T>;
}

#endif


