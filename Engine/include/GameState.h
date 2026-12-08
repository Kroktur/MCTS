#ifndef GAMESTATE_F
#define GAMESTATE_F

#pragma once
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>
#include <KTR/Tools/KTR_Random.h>

//Don't ask yourself why, I'm just crazy.
namespace mcts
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
#define HasFunction(name) \
template<typename T,typename Rt,typename ...ArgsT> \
concept has_function_##name = requires(T t, ArgsT...args) \
{ \
	{ t.name(args...) } -> std::same_as<Rt>; \
}; \
template<typename ,typename ,typename ...> \
struct has_function_##name##_trait : std::false_type{}; \
template<typename T,typename Rt,typename ...ArgsT> requires(has_function_##name<T,Rt,ArgsT...>) \
struct has_function_##name##_trait<T,Rt,ArgsT...> : std::true_type{}; \
template<typename T,typename Rt,typename ...ArgsT> \
static constexpr bool has_function_##name##_v = has_function_##name##_trait<T,Rt,ArgsT...>::value;

#define HasFunctionStatic(name) \
template<typename T,typename Rt,typename ...ArgsT> \
concept has_function_static_##name = requires(T t, ArgsT...args) \
{ \
	{ T::name(args...) } -> std::same_as<Rt>; \
}; \
template<typename ,typename ,typename ...> \
struct has_function_static_##name##_trait : std::false_type{}; \
template<typename T,typename Rt,typename ...ArgsT> requires(has_function_static_##name<T,Rt,ArgsT...>) \
struct has_function_static_##name##_trait<T,Rt,ArgsT...> : std::true_type{}; \
template<typename T,typename Rt,typename ...ArgsT> \
static constexpr bool has_function_static_##name##_v = has_function_static_##name##_trait<T,Rt,ArgsT...>::value;



HasFunction(GetPlayerIdImpl);
HasFunction(GetPlayerResultImpl);
HasFunction(PlayImpl);
HasFunctionStatic(playerCountImpl);
HasFunction(IsTerminalImpl);
HasFunction(GetLegalMovesImpl);
HasFunction(SimulatePlayImpl);
HasFunction(UctBonusImpl);
HasFunction(SimulateBiasPlayImpl);
namespace mcts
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

		[[nodsicard]] info_t::ft_type GetPlayerResult(info_t::player_id_t id) const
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
		[[nodsicard]] bool IsTerminal() const
		{
			if constexpr (has_function_IsTerminalImpl_v<const crtp_type, bool>)
				return static_cast<const crtp_type*>(this)->IsTerminalImpl();
			return true;
		}
		[[nodsicard]] void GetLegalMoves(std::vector<info_t::move_t>& vector, KTR::Random::default_bit_gen_type& gen) const
		{
			if constexpr (has_function_GetLegalMovesImpl_v<const crtp_type, void, std::vector<info_t::move_t>&, KTR::Random::default_bit_gen_type&>)
				static_cast<const crtp_type*>(this)->GetLegalMovesImpl(vector, gen);
		}
		void SimulatePlay(KTR::Random::default_bit_gen_type& gen)
		{
			if constexpr (has_function_SimulatePlayImpl_v<crtp_type, void, KTR::Random::default_bit_gen_type&>)
				static_cast<crtp_type*>(this)->SimulatePlayImpl(gen);
		}
		info_t::ft_type UctBonus(info_t::move_t move) const
		{
			if constexpr (has_function_UctBonusImpl_v<const crtp_type, info_t::ft_type, info_t::move_t>)
				return static_cast<const crtp_type*>(this)->UctBonusImpl(move);
			return static_cast<info_t::ft_type>(0);
		}
		info_t::move_t SimulateBiasPlay(KTR::Random::default_bit_gen_type& gen) const
		{
			if constexpr (has_function_SimulateBiasPlayImpl_v<const crtp_type, info_t::move_t, KTR::Random::default_bit_gen_type&>)
				return static_cast<const crtp_type*>(this)->SimulateBiasPlayImpl(gen);
			return info_t::invalidMove;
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


