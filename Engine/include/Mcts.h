#ifndef MCTS_F
#define MCTS_F

#pragma once
#include <assert.h>
#include <cmath>
#include <cstdint>
#include <inttypes.h>
#include <vector>
#include "GameState.h"
#include <numbers>

#include "KTR/Tools/KTR_Random.h"
#include "KTR/Tools/KTR_Chrono.h"

//TODO Implement MCTS Solver
//https://www.researchgate.net/publication/220962507_Monte-Carlo_Tree_Search_Solver


namespace mcts
{
	template<typename T>
	using container_t = std::vector<T>;

	using node_id_t = std::uint32_t;
	static constexpr node_id_t invalidNodeId = std::numeric_limits<node_id_t>::max();

	struct Node
	{
		node_id_t parent = invalidNodeId;
	};
	using node_t = Node;
	
	struct Child
	{
		std::uint32_t childCount = 0;
		node_id_t firstChild = invalidNodeId;
	};
	using child_t = Child;

	using move_id_t = GameStateInfo::move_t;
	static constexpr move_id_t invalidMove = GameStateInfo::invalidMove;

	struct Move
	{
		move_id_t action = invalidMove;
	};
	using move_t = Move;

	using ft_t = GameStateInfo::ft_type;
	static  constexpr  ft_t invalidFt = GameStateInfo::invalidFt;
	using player_id_t = GameStateInfo::player_id_t;
	static constexpr  player_id_t invalidPlayerId = GameStateInfo::invalidPlayerId;

	enum class StatFlags : std::uint8_t
	{
		None = 0,
		TerminalFlag = (1 << 0),
		SolvedFlag = (1 << 1)
	};

	enum class SolveResult : std::uint8_t
	{
		Unknown = 0,
		Loss = (1 << 2),
		Draw = (1 << 3),
		Win = (1 << 4)
	};

	struct Stats
	{
		std::uint32_t n = 0;
		ft_t w = 0;
	};

	using stats_t = Stats;

	struct Infos
	{
		player_id_t playerId = invalidPlayerId;
		std::uint8_t flags = static_cast<std::uint8_t>(StatFlags::None);
	};

	using infos_t = Infos;

	template<ValidGameStateT T,ft_t CV>
	struct NodeTree;

	template<ValidGameStateT T, ft_t CV>
	struct Area
	{
		using game_state_t = T;
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		friend struct NodeTree<T,CV>;
		Area() = default;
		Area(const Area&) = default;
		Area(Area&&) noexcept = default;
		Area& operator=(const Area&) = default;
		Area& operator=(Area&&) noexcept = default;
		~Area() = default;

		Area(std::size_t maxSize)
		{
			ReserveVec(maxSize);
			ResizeVec(maxSize);
		}
		template<bool clearVector = false>
		void Clear()
		{
			size = 0;
			if constexpr (clearVector)
			{
				ClearVec();
				this->ResizeVec(stats.capacity());
			}
		}
		void Allocate(std::size_t count)
		{
			assert(CanAllocate(count) && "size is full");
			size += count;
		}
		[[nodiscard]] bool CanAllocate(std::size_t count) const 
		{
			return (parents.size() - size) >= count;
		}
		[[nodiscard]] std::size_t Size() const
		{
			return size;
		}
		void ClearNode(node_id_t id)
		{
			parents[id] = {};
			stats[id] = {};
			children[id] = {};
			actions[id] = {};
			infos[id] = {};
		}
		void CopyNode(Area& src,node_id_t srcId,node_id_t dstId)
		{
			parents[dstId] = src.parents[srcId];
			stats[dstId] = src.stats[srcId];
			children[dstId] = src.children[srcId];
			actions[dstId] = src.actions[srcId];
			infos[dstId] = src.infos[srcId];
		}
	private:
		void ReserveVec(std::size_t capacity)
		{
			parents.reserve(capacity);
			stats.reserve(capacity);
			children.reserve(capacity);
			actions.reserve(capacity);
			infos.reserve(capacity);
		}
		void ClearVec()
		{
			parents.clear();
			stats.clear();
			children.clear();
			actions.clear();
			infos.clear();
		}
		void ResizeVec(std::size_t size_)
		{
			parents.resize(size_);
			stats.resize(size_);
			children.resize(size_);
			actions.resize(size_);
			infos.resize(size_);
		}
		container_t<node_t> parents = {};
		container_t<stats_t> stats = {};
		container_t<child_t> children = {};
		container_t<move_t> actions = {};
		container_t<infos_t> infos = {};
		std::size_t size = 0; 
	};


	template<ValidGameStateT T,ft_t CV = std::numbers::sqrt2_v<ft_t>>
	struct NodeTree
	{
		using game_state_t = T;
		static constexpr ft_t C = CV;

		using Area_t = Area <game_state_t,C> ;
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		static constexpr node_id_t root = static_cast<node_id_t>(0);
	public:
		NodeTree(const game_state_t& startState,std::size_t maxSize,KTR::Random::default_value_type seed = KTR::Random::default_seed_gen_type()()) : m_gen(seed)
		{
			
			m_areas[0] = Area_t(maxSize);
			m_areas[1] = Area_t(maxSize);
			m_current = &m_areas[0];
			m_other = &m_areas[1];

			assert(m_current->CanAllocate(1) && "error no allocation possible");
			m_current->Allocate(1);

			m_current->actions[root].action = invalidMove;
			m_current->infos[root].playerId = startState.GetPlayerId();

			m_rootGameState = m_copyRootGameState = startState;
		}
		NodeTree(const NodeTree& other) = delete;
		NodeTree& operator=(const NodeTree&) = delete;
		NodeTree(NodeTree&& other) noexcept
		{
			bool first = false;
			if (other.m_current == &other.m_areas[0])
				first = true;
			m_gen = std::move(other.m_gen);
			m_areas = std::move(other.m_areas);
			m_moves = std::move(other.m_moves);
			m_rootGameState = std::move(other.m_rootGameState);
			m_copyRootGameState = std::move(other.m_copyRootGameState);
			m_current = &m_areas[first == true ? 0 : 1];
			m_other = &m_areas[first == true ? 1 : 0];
			other.m_current = nullptr;
			other.m_other = nullptr;
		}
		~NodeTree() = default;

		NodeTree& operator=(NodeTree&& other) noexcept
		{
			if (&other == this)
				return *this;

			bool first = false;
			if (other.m_current == &other.m_areas[0])
				first = true;
			m_gen = std::move(other.m_gen);
			m_areas = std::move(other.m_areas);
			m_moves = std::move(other.m_moves);
			m_rootGameState = std::move(other.m_rootGameState);
			m_copyRootGameState = std::move(other.m_copyRootGameState);
			m_current = &m_areas[first == true ? 0 : 1];
			m_other = &m_areas[first == true ? 1 : 0];
			other.m_current = nullptr;
			other.m_other = nullptr;
			return *this;
		}
	public:
		void UpdateTree(move_id_t move)
		{
			auto& children = m_current->children[static_cast<std::size_t>(root)];
			node_id_t child = children.firstChild;
			node_id_t it = invalidNodeId;
			for (std::size_t i = 0; i < children.childCount ; ++i, ++child)
			{
				if (m_current->actions[static_cast<std::size_t>(child)].action != move)
					continue;
				it = child;
				break;
			}
			SwapTree(it, move);
		}
		using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
		template<KTR::duration::ValidDurationType durT>
		move_id_t PickAction(durT duration, std::size_t maxSim)
		{
			static constexpr std::size_t sampling = 32;
			auto t0 = clock_type::Now();
			for (std::size_t i = 0; i < sampling; ++i)
			{
				m_rootGameState = m_copyRootGameState;
				node_id_t node = Select(root);
				if (node == invalidNodeId)
					continue;
				if (Expand(node))
					Simulate(node, maxSim);
				RetroPropagation(node);
			}
			auto t1 = clock_type::Now();
			auto delta = t1 - t0;
			duration -= delta;

			while (duration > delta)
			{
				t0 = clock_type::Now();
				for (std::size_t i = 0; i < sampling; ++i)
				{
					m_rootGameState = m_copyRootGameState;
					node_id_t node = Select(root);
					if (node == invalidNodeId)
						continue;
					if (Expand(node))
						Simulate(node, maxSim);
					RetroPropagation(node);
				}
				t1 = clock_type::Now();
				duration -= (t1 - t0);
			}

			node_id_t result = Best(root);
			if (result == root)
				return invalidMove;
			move_id_t moveR = m_current->actions[result].action;
			SwapTree(result, moveR);
			return moveR;
		}

	private:
		[[nodiscard]] node_id_t Best(node_id_t current)
		{
			auto& children = m_current->children[static_cast<std::size_t>(current)];
			node_id_t id = invalidNodeId;
			
			node_id_t startChild = children.firstChild;
			std::uint32_t bestN = 0;

			for (std::size_t i = 0 ; i < children.childCount ; ++i,++startChild)
			{
				auto& cStat = m_current->stats[static_cast<std::size_t>(startChild)];

				if (cStat.n <= bestN)
					continue;
				bestN = cStat.n;
				id = startChild;
			}

			if (id == invalidNodeId)
				return current;

			return id;
		}
		void SwapTree(node_id_t newRoot,move_id_t move)
		{

			m_copyRootGameState.Play(move);
			m_rootGameState = m_copyRootGameState;
			m_other->template Clear<false>();
			assert(m_other->CanAllocate(m_current->Size()) && "allocation error size not compatible");

			Area_t* copy = m_current;
			m_current = m_other;
			m_other = copy;

			m_current->Allocate(1);
			m_current->ClearNode(root);

			if (newRoot != invalidNodeId)
			{
				m_current->stats[static_cast<std::size_t>(root)] = m_other->stats[static_cast<std::size_t>(newRoot)];
				m_current->infos[static_cast<std::size_t>(root)] = m_other->infos[static_cast<std::size_t>(newRoot)];
			}
			
			m_current->infos[static_cast<std::size_t>(root)].playerId = m_rootGameState.GetPlayerId();

			if (newRoot == invalidNodeId)
				return;
			
			m_current->children[static_cast<std::size_t>(root)].firstChild = newRoot;

			for (std::size_t i = 0 ; i < m_current->Size() ; ++i)
			{
				
				node_id_t srcSelf = m_current->children[i].firstChild;
				m_current->children[i] = {};

				child_t& srcChildren = m_other->children[srcSelf];
				if (srcChildren.firstChild == invalidNodeId || srcChildren.childCount == 0)
					continue;

				node_id_t fDst = static_cast<node_id_t>(m_current->Size());
				node_id_t fSrc= srcChildren.firstChild;
				m_current->Allocate(srcChildren.childCount);

				child_t& dstChildren = m_current->children[i];
				dstChildren.firstChild = fDst;
				dstChildren.childCount = srcChildren.childCount;

				for (std::size_t cI = 0 ; cI < srcChildren.childCount ; ++cI, ++fSrc,++fDst)
				{
					m_current->CopyNode(*m_other, fSrc, fDst);
					m_current->parents[static_cast<std::size_t>(fDst)].parent = static_cast<node_id_t>(i);
					m_current->children[static_cast<std::size_t>(fDst)].firstChild = fSrc;
				}
			}
		} 
		[[nodiscard]] node_id_t Select(node_id_t current)
		{
			for (;;)
			{
				if (m_current->stats[static_cast<std::size_t>(current)].n == 0 && m_current->parents[static_cast<std::size_t>(current)].parent != invalidNodeId)
					return current;

				if (current != root)
					m_rootGameState.Play(m_current->actions[static_cast<std::size_t>(current)].action);

				if (m_current->infos[static_cast<std::size_t>(current)].flags
					& (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag)))
					return current;

				if (m_current->children[static_cast<std::size_t>(current)].firstChild == invalidNodeId)
				{
					if (!TryExpandChild(current))
					{
						return current;
					}
				}

				auto& children = m_current->children[static_cast<std::size_t>(current)];
				auto& stat = m_current->stats[static_cast<std::size_t>(current)];
				node_id_t id = invalidNodeId;

				ft_t log = std::log(static_cast<ft_t>(stat.n));
				ft_t res = std::numeric_limits<ft_t>::lowest();
				node_id_t curChild = children.firstChild;

				for (std::uint32_t i = 0; i < children.childCount; ++i, ++curChild)
				{
					auto& cStat = m_current->stats[static_cast<std::size_t>(curChild)];

					if (cStat.n == 0)
						return curChild;

					ft_t nInv = static_cast<ft_t>(1) / static_cast<ft_t>(cStat.n);
					ft_t exploitation = cStat.w * nInv;
					ft_t exploration = std::sqrt(log * nInv);
					ft_t uct = exploitation + C * exploration;

					uct += m_rootGameState.UctBonus(m_current->actions[static_cast<std::size_t>(curChild)].action) * nInv;

					if (uct <= res)
						continue;

					res = uct;
					id = curChild;
				}
				if (id == invalidNodeId)
					break;

				current = id;
			}
			return current;
		}
		[[nodiscard]] bool Expand(node_id_t current)
		{
			if (current == root)
				return false;

			auto& infos = m_current->infos[static_cast<std::size_t>(current)];

			if (m_current->stats[static_cast<std::size_t>(current)].n != 0)
			{
				if (infos.flags & (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag)))
					return false;
				return true;
			}
			m_rootGameState.Play(m_current->actions[static_cast<std::size_t>(current)].action);
			infos.playerId = m_rootGameState.GetPlayerId();

			if (!m_rootGameState.IsTerminal())
				return true;
				
			infos.flags |= static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag);

			return false;
		}
		void Simulate(node_id_t current, std::size_t maxSim)
		{
			if (current == root)
				return;

			for (std::size_t i = 0; i < maxSim; ++i)
			{
				m_rootGameState.SimulatePlay(m_gen);
				if (m_rootGameState.IsTerminal())
					return;
			}
		}
		void RetroPropagation(node_id_t current)
		{
			if (current == invalidNodeId ||current == root)
				return;

			std::array<ft_t, playerCount> res;
			for (player_id_t i = 0; i < playerCount; ++i)
				res[static_cast<std::size_t>(i)] = m_rootGameState.GetPlayerResult(i);

			while (current != invalidNodeId)
			{
				node_id_t parent = m_current->parents[static_cast<std::size_t>(current)].parent;
				auto& stat = m_current->stats[static_cast<std::size_t>(current)];
				++stat.n;
				if (parent != invalidNodeId)
				{
					player_id_t player = m_current->infos[static_cast<std::size_t>(parent)].playerId;
					assert(player < playerCount);
					stat.w += res[static_cast<std::size_t>(player)];
				}
				current = parent;
			}
		}
		[[nodiscrad]] bool TryExpandChild(node_id_t parent)
		{
			m_rootGameState.GetLegalMoves(m_moves,m_gen);

			if (!m_current->CanAllocate(m_moves.size()) || m_moves.empty())
				return false;

			std::size_t last = m_current->Size();
			m_current->Allocate(m_moves.size());

			auto& children = m_current->children[static_cast<std::size_t>(parent)];
			children.firstChild = static_cast<node_id_t>(last);
			children.childCount = static_cast<std::uint32_t>(m_moves.size());
			
			for (std::size_t i = 0 ; i < m_moves.size() ; ++i,++last)
			{
				m_current->ClearNode(static_cast<node_id_t>(last));
				m_current->parents[last].parent = parent;
				m_current->actions[last].action = m_moves[i];
			}
			return true;
		}
	private:
		std::array<Area_t, 2> m_areas;
		game_state_t m_rootGameState;
		game_state_t m_copyRootGameState;
		Area_t* m_current = nullptr;
		Area_t* m_other = nullptr;
		KTR::Random::default_bit_gen_type m_gen;
		std::vector<move_id_t> m_moves;
	};



}
#endif
