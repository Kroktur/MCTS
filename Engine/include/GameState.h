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
	struct GameStateInfo
	{
		using player_id_t = std::uint8_t;
		static constexpr player_id_t invalidPlayerId = std::numeric_limits<player_id_t>::max();
		using ft_type = float;
		static constexpr ft_type invalidFt = std::numeric_limits<ft_type>::infinity();
		using move_t = std::uint64_t;
		static constexpr move_t invalidMove = std::numeric_limits<move_t>::max();

	};
}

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
	template<typename crtpT>
	struct GameState
	{
		using crtp_type = crtpT;
		using info_t = GameStateInfo;

		[[nodiscard]] static constexpr info_t::player_id_t GetPlayerCount() {
			if constexpr (has_function_static_playerCountImpl_v<crtp_type, std::uint8_t>)
				return crtp_type::playerCountImpl();
			return info_t::invalidPlayerId;
		}

		[[nodiscard]] info_t::player_id_t GetPlayerId() const
		{
			if constexpr (has_function_GetPlayerIdImpl_v<const crtp_type, std::uint8_t>)
				return static_cast<const crtp_type*>(this)->GetPlayerIdImpl();
			return info_t::invalidPlayerId;
		}

		[[nodiscard]] info_t::ft_type GetPlayerResult(info_t::player_id_t id) const
		{
			if constexpr (has_function_GetPlayerResultImpl_v<const crtp_type, info_t::ft_type, std::uint8_t>)
				return static_cast<const crtp_type*>(this)->GetPlayerResultImpl(id);
			return info_t::invalidFt;
		}
		void Play(info_t::move_t move)
		{
			if  constexpr (has_function_PlayImpl_v<crtp_type, void, info_t::move_t>)
				static_cast<crtp_type*>(this)->PlayImpl(move);
		}
		[[nodiscard]] bool IsTerminal() const
		{
			if constexpr (has_function_IsTerminalImpl_v<const crtp_type, bool>)
				return static_cast<const crtp_type*>(this)->IsTerminalImpl();
			return true;
		}
		void GetLegalMoves(std::vector<info_t::move_t>& vector, KTR::Random::default_bit_gen_type& gen) const
		{
			if constexpr (has_function_GetLegalMovesImpl_v<const crtp_type, void, std::vector<info_t::move_t>&, KTR::Random::default_bit_gen_type&>)
				static_cast<const crtp_type*>(this)->GetLegalMovesImpl(vector, gen);
		}
		void SimulatePlay(KTR::Random::default_bit_gen_type& gen)
		{
			if constexpr (has_function_SimulatePlayImpl_v<crtp_type, void, KTR::Random::default_bit_gen_type&>)
				static_cast<crtp_type*>(this)->SimulatePlayImpl(gen);
		}
		[[nodiscard]] info_t::ft_type UctBonus(info_t::move_t move) const
		{
			if constexpr (has_function_UctBonusImpl_v<const crtp_type, info_t::ft_type, info_t::move_t>)
				return static_cast<const crtp_type*>(this)->UctBonusImpl(move);
			return static_cast<info_t::ft_type>(0);
		}
		void Evaluate()
		{
			if constexpr (has_function_EvaluateImpl<crtp_type, void>)
				 static_cast<crtp_type*>(this)->EvaluateImpl();
		}
	
	};


	template<typename T>
	struct is_valid_game_state : std::false_type {};
	template<typename T> requires(std::is_base_of_v<GameState<T>, T>)
		struct is_valid_game_state<T> : std::true_type {};
	template<typename T>
	struct is_valid_game_state<GameState<T>> : std::true_type {};
	template<typename T>
	static constexpr bool is_valid_game_state_v = is_valid_game_state<T>::value;

	template<typename T>
	concept ValidGameStateT = is_valid_game_state_v<T>;
}

#endif


