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
		TerminalFlag = (1 << 0),
		SolvedFlag = (1 << 1),
		None = 0
	};

	enum class SolveResult : std::uint8_t
	{
		Unknown = 0,
		Win = (1 << 0),
		Loss = (1 << 1),
		Draw = (1 << 2)
	};

	template<std::uint32_t playerCountT>
	struct Stats
	{
		static constexpr std::uint32_t playerCount = playerCountT;
		std::uint32_t n = 0;
		std::array<ft_t, playerCount> w = {};
		std::array<SolveResult, playerCount> results = {};
		player_id_t playerId = invalidPlayerId;
		std::uint8_t flags = static_cast<std::uint8_t>(StatFlags::None);
	};

	template<std::uint32_t playerCountT>
	using stats_t = Stats<playerCountT>;

	template<ValidGameStateT T,ft_t CV>
	struct NodeTree;

	template<ValidGameStateT T, ft_t CV>
	struct Area
	{
		using game_state_t = T;
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		friend class NodeTree<T,CV>;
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
	private:
		void ReserveVec(std::size_t capacity)
		{
			parents.reserve(capacity);
			stats.reserve(capacity);
			children.reserve(capacity);
			actions.reserve(capacity);
		}
		void ClearVec()
		{
			parents.clear();
			stats.clear();
			children.clear();
			actions.clear();
		}
		void ResizeVec(std::size_t size_)
		{
			parents.resize(size_);
			stats.resize(size_);
			children.resize(size_);
			actions.resize(size_);
		}
		container_t<node_t> parents = {};
		container_t<stats_t<playerCount>> stats = {};
		container_t<child_t> children = {};
		container_t<move_t> actions = {};
		std::size_t size = 0;
	};


	template<ValidGameStateT T,ft_t CV = std::numbers::sqrt2_v<ft_t>>
	struct NodeTree
	{
		using game_state_t = T;
		static constexpr ft_t C = CV;
		static constexpr  std::size_t minSimUCT = 0;

		using Area_t = Area < game_state_t,C > ;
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
			m_current->actions[0].action = invalidMove;
			m_current->stats[0].playerId = startState.GetPlayerId();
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
			auto& children = m_current->children[root];
			node_id_t child = children.firstChild;
			node_id_t it = invalidNodeId;
			for (std::size_t i = 0; i < children.childCount ; ++i, ++child)
			{
				if (m_current->actions[child].action != move)
					continue;
				it = child;
				break;
			}
			SwapTree(it, move);
		}
		move_id_t PickAction(std::size_t maxIteration, std::size_t maxSim)
		{
			for (std::size_t i = 0; i < maxIteration ;++i)
			{
				m_rootGameState = m_copyRootGameState;
				node_id_t node = Select(root);
				if (node == invalidNodeId)
					continue;
				if (Expand(node))
					Simulate(node, maxSim);
				RetroPropagation(node);
			}
			node_id_t result = Best(root);
			if (result == root)
				return invalidMove;
			move_id_t moveR = m_current->actions[result].action;
			SwapTree(result,moveR);
			return moveR;
		}
	private:
		node_id_t Best(node_id_t current)
		{
			auto& children = m_current->children[current];
			node_id_t id = invalidNodeId;
			node_id_t startChild = children.firstChild;
			std::uint32_t bestN = 0;
			for (std::size_t i = 0 ; i < children.childCount ; ++i,++startChild)
			{
				auto& cStat = m_current->stats[startChild];
				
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
			m_current->parents[0].parent = invalidNodeId;
			m_current->actions[0].action = invalidMove;
			m_current->children[0] = {};

			if (newRoot == invalidNodeId)
				m_current->stats[0] = {};
			else 
				m_current->stats[0] = m_other->stats[newRoot];

			m_current->stats[0].playerId = m_rootGameState.GetPlayerId();

			if (newRoot == invalidNodeId)
				return;

			// we consider that firstChild is the "real" self id
 			m_current->children[0].firstChild = newRoot;

			for (std::size_t i = 0 ; i < m_current->Size() ; ++i)
			{
				// get the current
				node_id_t srcSelf = m_current->children[i].firstChild;
				// reset the real children
				m_current->children[i] = {};

				// get the src children 
				child_t& srcChildren = m_other->children[srcSelf];

				// if no child continue
				if (srcChildren.firstChild == invalidNodeId || srcChildren.childCount == 0)
					continue;

			
				// get the ids dst and src 
				node_id_t fDst = static_cast<node_id_t>(m_current->Size());
				node_id_t fSrc= srcChildren.firstChild;
				// allocate the child
				m_current->Allocate(srcChildren.childCount);

				child_t& dstChildren = m_current->children[i];
				dstChildren.firstChild = fDst;
				dstChildren.childCount = srcChildren.childCount;

				for (std::size_t cI = 0 ; cI < srcChildren.childCount ; ++cI, ++fSrc,++fDst)
				{ 
					m_current->parents[fDst].parent = static_cast<node_id_t>(i);
					m_current->children[fDst] = {};
					m_current->children[fDst].firstChild = fSrc;
					m_current->stats[fDst] = m_other->stats[fSrc];
					m_current->actions[fDst] = m_other->actions[fSrc];
				}

			}
		} 
		node_id_t Select(node_id_t current)
		{
			// while true better
			for (;;)
			{
				// case it is never visited  and it is not the parent
				if (m_current->stats[current].n == 0 && m_current->parents[current].parent != invalidNodeId)
					return current;
				// if the game is terminated


				if (current != root)
					m_rootGameState.Play(m_current->actions[current].action);

				if (m_current->stats[current].flags & (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag)))
					return current;


				// if no child create it 
				if (m_current->children[current].firstChild == invalidNodeId)
				{
					if (!TryExpandChild(current))
					{
						return current;
					}
				}

				// take the references after expend to avoid bugs
				auto& children = m_current->children[current];
				auto& stat = m_current->stats[current];

				node_id_t id = invalidNodeId;

				if (stat.n < minSimUCT)
				{
					move_id_t move = m_rootGameState.SimulateBiasPlay(m_gen);
					if (move != invalidMove)
					{
						for (std::size_t i = 0; i < children.childCount; ++i)
						{
							if (move != m_current->actions[children.firstChild + i].action)
								continue;
							id = children.firstChild + i;
							break;
							
						}
					}
					else
						id = children.firstChild;
					
				}
				else
				{
					// log for uct
					ft_t log = std::log(stat.n);

					ft_t res = std::numeric_limits<ft_t>::lowest();

					node_id_t curChild = children.firstChild;
					for (std::uint32_t i = 0; i < children.childCount; ++i, ++curChild)
					{
						auto& cStat = m_current->stats[curChild];

						//TODO add solved flag to avoid loop on the same state
						/*if (cStat.flags & static_cast<std::uint8_t>(StatFlags::SolvedFlag))
							continue;*/

						// if node unvisited return it 
						if (cStat.n == 0)
						{
							return curChild;
						}

						ft_t nInv = static_cast<ft_t>(1) / static_cast<ft_t>(cStat.n);
						// take the w from the right player
						ft_t exploitation = cStat.w[stat.playerId] * nInv;
						ft_t exploration = std::sqrt(log * nInv);
						ft_t uct = exploitation + C * exploration;

						// decrease as n increases to avoid loop on the same state
						uct += m_rootGameState.UctBonus(m_current->actions[curChild].action) * nInv;


						if (uct <= res)
							continue;

						res = uct;
						id = curChild;
					}
				}
				if (id == invalidNodeId)
					return current;
				current = id;
			}
			// should never go here
			return invalidNodeId;
		}
		bool Expand(node_id_t current)
		{
			if (current == root)
				return false;
			// if not new node
			auto& stat = m_current->stats[current];
			if (stat.n != 0)
			{
				// if terminate state false 
				if (stat.flags & (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag)))
					return false;
				// if state already create true to avoid loop on the same state
				return true;
			}
			m_rootGameState.Play(m_current->actions[current].action);
			stat.playerId = m_rootGameState.GetPlayerId();
			if (!m_rootGameState.IsTerminal())
				return true;
				
			stat.flags |= static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag);

			for (player_id_t i = 0; i < playerCount; ++i)
			{
				// if the player won set the result to win else if lost set to loss else draw
				stat.results[i] = m_rootGameState.GetPlayerResult(i) == 1.0 ? SolveResult::Win 
				: m_rootGameState.GetPlayerResult(i) == 0.0 ? SolveResult::Loss 
				: SolveResult::Draw;
			}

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
				res[i] = m_rootGameState.GetPlayerResult(i);

			while (current != invalidNodeId)
			{
				auto& stat = m_current->stats[current];
				++stat.n;
				for (player_id_t i = 0; i < playerCount; ++i)
				{
					stat.w[i] += res[i];
				}
				current = m_current->parents[current].parent;
			}
			
		}
		bool TryExpandChild(node_id_t parent)
		{
			// get the moves
			m_rootGameState.GetLegalMoves(m_moves,m_gen);

			// store the last will be the first child
			std::size_t last = m_current->Size();
			// if full return false of empty (useless security)
			if (!m_current->CanAllocate(m_moves.size()) || m_moves.empty())
				return false;
			// allocate 
			m_current->Allocate(m_moves.size());
			// set children 
			m_current->children[parent].firstChild = last;
			m_current->children[parent].childCount = m_moves.size();
			// for all child
			for (std::size_t i = 0 ; i < m_moves.size() ; ++i,++last)
			{
				// set the parent 
				m_current->parents[last ].parent = parent;
				// set the action 
				m_current->actions[last ].action = m_moves[i];
				// reset other 
				m_current->children[last ] = {};
				m_current->stats[last ] = {};
			}
			return true;
		}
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
