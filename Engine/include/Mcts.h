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
#include "MyAtomic.h"
#include<thread>

#include "WhileThreadLoop.h"
//TODO Implement MCTS Solver
//https://www.researchgate.net/publication/220962507_Monte-Carlo_Tree_Search_Solver
//TODO doxygen documentation

namespace AI21::mcts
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
		std::uint8_t flag = 0;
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

	template<ValidGameStateT T, std::size_t simCountT, ft_t CV, ft_t vlossT >
	struct NodeTree;

	template<ValidGameStateT T, std::size_t simCountT, ft_t CV, ft_t vlossT >
	struct Area
	{
		using game_state_t = T;
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		friend struct NodeTree<T,simCountT,CV,vlossT>;
		template<validAtomicT atomicT>
		using volatileAddr_t = threads::VolatileAddr<atomicT>;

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
		// NON SAFE
		void Allocate(std::size_t count)
		{
			assert(CanAllocate(count) && "size is full");
			size += count;
		}

		[[nodiscard]] bool SafeTryAllocate(std::size_t count,std::size_t& oldLast)
		{
			volatileAddr_t<std::size_t> sizeAddr(&size);
			std::size_t expected = sizeAddr.Load();
			for (;;)
			{
				if (expected > parents.size() || (parents.size() - expected) < count)
					return false;

				std::size_t result = sizeAddr.CompareExchange(expected + count, expected);
				if ( result == expected)
				{
					oldLast = expected;
					return true;
				}
				expected = result;
			}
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

	 

	template<ValidGameStateT T,std::size_t simCountT = 100,ft_t CV = std::numbers::sqrt2_v<ft_t>,ft_t vlossT = static_cast<ft_t>(1.0)>
	struct NodeTree
	{
		using game_state_t = T;
		static constexpr ft_t C = CV;
		static constexpr ft_t vLoss = vlossT;
		static constexpr std::size_t maxSim = simCountT;
		using Area_t = Area <game_state_t,maxSim,C,vLoss> ;
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		static constexpr node_id_t root = static_cast<node_id_t>(0);
		template<validAtomicT atomicT>
		using volatileAddr_t = threads::VolatileAddr<atomicT>;
		struct ThreadContext
		{
			game_state_t state;                         
			KTR::Random::default_bit_gen_type gen;      
			std::vector<move_id_t> moves;              
			std::array<ft_t, playerCount> res{};
			ThreadContext(const game_state_t& s, auto seed) : state(s), gen(seed) {}
		};
	public:
		NodeTree(std::size_t threadCount,const game_state_t& startState,std::size_t maxSize,KTR::Random::default_value_type seed = KTR::Random::default_seed_gen_type()()) : m_context(startState,seed) , m_threadCount(threadCount)
		{
			
			m_areas[0] = Area_t(maxSize);
			m_areas[1] = Area_t(maxSize);
			m_current = &m_areas[0];
			m_other = &m_areas[1];

			assert(m_current->CanAllocate(1) && "error no allocation possible");
			m_current->Allocate(1);

			m_current->actions[root].action = invalidMove;
			m_current->infos[root].playerId = startState.GetPlayerId();

			m_copyRootGameState = startState;
			m_pool = std::make_unique<threads::WhileThreadPool<KTR::Meta::typelist<ThreadContext>,NodeTree::ExecuteLoop>>(m_threadCount, static_cast<void*>(this),m_context);
		}
		NodeTree(const NodeTree& other) = delete;
		NodeTree(NodeTree&& other) noexcept = delete;
		~NodeTree() = default;
		NodeTree& operator=(const NodeTree&) = delete;
		NodeTree& operator=(NodeTree&& other) noexcept = delete;
	public:
		using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
		template<KTR::duration::ValidDurationType durT>
		durT UpdateTree(move_id_t move)
		{
			auto prev = clock_type::Now();
			m_pool->Pause();
			auto& children = m_current->children[static_cast<std::size_t>(root)];
			node_id_t child = children.firstChild;
			node_id_t it = invalidNodeId;
			for (std::size_t i = 0; i < static_cast<std::size_t>(children.childCount) ; ++i, ++child)
			{
				if (m_current->actions[static_cast<std::size_t>(child)].action != move)
					continue;
				it = child;
				break;
			}
			SwapTree(it, move);
			m_pool->Resume();
			auto now = clock_type::Now();

			return KTR::chrono::Function::DurationCast<durT>(now - prev);

		}
		using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
		static void ExecuteLoop(void* mctsPtr,ThreadContext& context)
		{
			static constexpr std::size_t sampling = 16;
			NodeTree* ptr = static_cast<NodeTree*>(mctsPtr);

			for (std::size_t i = 0; i < sampling; ++i)
			{
				context.state = ptr->m_copyRootGameState;
				node_id_t node = ptr->Select(context, root);
				if (node == invalidNodeId)
					continue;

				if (ptr->Expand(node))
					NodeTree::Simulate(context, node, maxSim);

				for (player_id_t j = 0; j < static_cast<std::size_t>(playerCount); ++j)
					context.res[static_cast<std::size_t>(j)] = context.state.GetPlayerResult(j);
				ptr->RetroPropagation(context, node);
			}
		}
		template<KTR::duration::ValidDurationType durT>
		[[nodiscard]] move_id_t PickAction(durT duration,durT margin = KTR::duration::milli_seconds_type<>(0))
		{
			assert(duration > margin && "no time for pick an action");

			const auto deadline = duration - margin;
			
			std::this_thread::sleep_for(KTR::chrono::Function::DurationCast<KTR::duration::milli_seconds_type<>>(deadline));

			m_pool->Pause();
			node_id_t result = Best(root);
			if (result == root)
				return invalidMove;
			move_id_t moveR = m_current->actions[result].action;
			SwapTree(result, moveR);
			m_pool->Resume();
			return moveR;
		}
	private:
		[[nodiscard]] node_id_t Best(node_id_t current)
		{
			auto& children = m_current->children[static_cast<std::size_t>(current)];
			node_id_t id = invalidNodeId;
			
			node_id_t startChild = children.firstChild;
			std::uint32_t bestN = 0;

			for (std::size_t i = 0 ; i < static_cast<std::size_t>(children.childCount) ; ++i,++startChild)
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
			
			m_current->infos[static_cast<std::size_t>(root)].playerId = m_copyRootGameState.GetPlayerId();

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
		[[nodiscard]] node_id_t Select(ThreadContext& context,node_id_t current)
		{
			for (;;)
			{
				

				if (current != root)
					context.state.Play(m_current->actions[static_cast<std::size_t>(current)].action);

				volatileAddr_t<std::uint32_t> nAddr(&m_current->stats[static_cast<std::size_t>(current)].n);
				volatileAddr_t<std::uint8_t> flagAddr(&m_current->infos[static_cast<std::size_t>(current)].flags);
				std::uint32_t r = nAddr.FetchAdd(1);

				if (current != root)
				{
					volatileAddr_t<ft_t> wAddr(&m_current->stats[static_cast<std::size_t>(current)].w);
					wAddr.FetchSub(vLoss);
				}

				if (r == 0 && current != root)
				{
					if (context.state.IsTerminal())
						flagAddr.FetchOr(static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag));
					return current;
				}

				if (flagAddr.Load() & (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag)))
					return current;

				
				volatileAddr_t<node_id_t> fChildAddr(&m_current->children[static_cast<std::size_t>(current)].firstChild);
				if (fChildAddr.Load() == invalidNodeId)
				{
					if (!NodeTree::TryExpandChild(context,current))
					{
						return current;
					}
				}

				auto& children = m_current->children[static_cast<std::size_t>(current)];
				auto& stat = m_current->stats[static_cast<std::size_t>(current)];
				node_id_t id = invalidNodeId;

				ft_t log = std::log(static_cast<ft_t>(r + 1));
				ft_t res = std::numeric_limits<ft_t>::lowest();
				node_id_t curChild = fChildAddr.Load();
				std::size_t count = children.childCount;
				for (std::uint32_t i = 0; i < count; ++i, ++curChild)
				{
					auto& cStat = m_current->stats[static_cast<std::size_t>(curChild)];
					volatileAddr_t<std::uint32_t> nCAddr(&cStat.n);
					volatileAddr_t<ft_t> wCAddr(&cStat.w);

					if (nCAddr.Load() == 0)
					{
						id = curChild;
						break;
					}

					ft_t nInv = static_cast<ft_t>(1) / static_cast<ft_t>(nCAddr.Load());
					ft_t exploitation = wCAddr.Load() * nInv;
					ft_t exploration = std::sqrt(log * nInv);
					ft_t uct = exploitation + C * exploration;

					uct += context.state.UctBonus(m_current->actions[static_cast<std::size_t>(curChild)].action) * nInv;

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
		[[nodiscard]] bool Expand(node_id_t current) const 
		{
			if (current == root)
				return false;

			volatileAddr_t<std::uint8_t> flagAddr(&m_current->infos[static_cast<std::size_t>(current)].flags);
			std::uint8_t mask = (static_cast<std::uint8_t>(StatFlags::TerminalFlag) | static_cast<std::uint8_t>(StatFlags::SolvedFlag));
			if (flagAddr.Load() & mask)
				return false;
			return true;
		}
		static void Simulate(ThreadContext& context,node_id_t current, std::size_t maxSim)
		{
			if (current == root)
				return;

			for (std::size_t i = 0; i < maxSim; ++i)
			{
				context.state.SimulatePlay(context.gen);
				if (context.state.IsTerminal())
					return;
			}
			context.state.EvaluateImpl();
		}
		void RetroPropagation(ThreadContext& context,node_id_t current)
		{
			if (current == invalidNodeId ||current == root)
				return;


			while (current != invalidNodeId)
			{
				node_id_t parent = m_current->parents[static_cast<std::size_t>(current)].parent;
				auto& stat = m_current->stats[static_cast<std::size_t>(current)];
				if (parent != invalidNodeId)
				{
					player_id_t player = m_current->infos[static_cast<std::size_t>(current)].playerId;
					assert(player < playerCount);

					volatileAddr_t<ft_t> wAddr(&stat.w);
					wAddr.FetchAdd(context.res[static_cast<std::size_t>(player)] + vLoss);
				}
				current = parent;
			}
		}
		[[nodiscard]] bool TryExpandChild(ThreadContext& context,node_id_t parent)
		{
			volatileAddr_t<std::uint8_t> eAddr(&m_current->children[parent].flag);
			std::uint8_t result = eAddr.CompareExchange(1, 0);
			if (result != 0)
				return false;

			context.state.GetLegalMoves(context.moves,context.gen);

			if (context.moves.empty())
			{
				volatileAddr_t<std::uint8_t> f(&m_current->infos[static_cast<std::size_t>(parent)].flags);
				std::uint8_t mask = static_cast<std::uint8_t>(StatFlags::TerminalFlag)| static_cast<std::uint8_t>(StatFlags::SolvedFlag);
				f.FetchOr(mask);
				return false;
			}

			std::size_t last;
			if (!m_current->SafeTryAllocate(context.moves.size(), last))
				return false;

			node_id_t firstChildId = static_cast<node_id_t>(last);
			auto& children = m_current->children[static_cast<std::size_t>(parent)];

			
			std::uint32_t mover = context.state.GetPlayerId();
			for (std::size_t i = 0 ; i < context.moves.size() ; ++i,++last)
			{
				m_current->ClearNode(static_cast<node_id_t>(last));
				m_current->parents[last].parent = parent;
				m_current->actions[last].action = context.moves[i];
				m_current->infos[last].playerId = mover;
			}

			volatileAddr_t<node_id_t> fChildAddr(&children.firstChild);
			fChildAddr.Store(firstChildId);
			children.childCount = static_cast<std::uint32_t>(context.moves.size());

			return true;
		}
	private:
		std::array<Area_t, 2> m_areas;
		ThreadContext m_context;
		game_state_t m_copyRootGameState;
		Area_t* m_current = nullptr;
		Area_t* m_other = nullptr;
		std::size_t m_threadCount;
		std::unique_ptr<threads::WhileThreadPool<KTR::Meta::typelist<ThreadContext>, NodeTree::ExecuteLoop>> m_pool;
	};



}





#endif
