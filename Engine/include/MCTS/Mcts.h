#ifndef MCTS_F
#define MCTS_F

#pragma once
#include <assert.h>
#include <cmath>
#include <cstdint>
#include <inttypes.h>
#include <vector>
#include "MCTS/GameState.h"
#include <numbers>

#include "KTR/Tools/KTR_Random.h"
#include "KTR/Tools/KTR_Chrono.h"
#include "Threads/MyAtomic.h"
#include "ThreadS/WhileThreadLoop.h"


//TODO Implement MCTS Solver
//https://www.researchgate.net/publication/220962507_Monte-Carlo_Tree_Search_Solver


namespace AI21::mcts
{

	/**
	 * @brief Container type used to store MCTS data.
	 *
	 * @tparam T Type of the elements stored in the container.
	 */
	template<typename T>
	using container_t = std::vector<T>;

	/** @brief Identifier type used to reference nodes in the search tree. */
	using node_id_t = std::uint32_t;

	/** @brief Sentinel value representing an invalid node identifier. */
	static constexpr node_id_t invalidNodeId = std::numeric_limits<node_id_t>::max();

	/**
	 * @brief Stores the parent relationship of a search tree node.
	 */
	struct Node
	{
		/** @brief Identifier of the parent node, or invalidNodeId if none exists. */
		node_id_t parent = invalidNodeId;
	};

	/** @brief Alias for the node metadata type. */
	using node_t = Node;


	/**
	 * @brief Stores the child range associated with a search tree node.
	 *
	 * Children are represented by a contiguous range in the node storage.
	 */
	struct Child
	{
		/** @brief Number of children belonging to the node. */
		std::uint32_t childCount = 0;
		/** @brief Identifier of the first child, or invalidNodeId if there are none. */
		node_id_t firstChild = invalidNodeId;
		/** @brief Internal flag used to coordinate child expansion. */
		std::uint8_t flag = 0;
	};
	/** @brief Alias for the child metadata type. */
	using child_t = Child;
	/** @brief Type used to represent a game move identifier. */
	using move_id_t = GameStateInfo::move_t;
	/** @brief Sentinel value representing an invalid move. */
	static constexpr move_id_t invalidMove = GameStateInfo::invalidMove;

	/**
	 * @brief Stores the action associated with a search tree node.
	 */
	struct Move
	{
		/** @brief Encoded action represented by this node. */
		move_id_t action = invalidMove;
	};
	/** @brief Alias for the move storage type. */
	using move_t = Move;

	/** @brief Type used to represent evaluation values in the search tree. */
	using ft_t = GameStateInfo::ft_type;
	/** @brief Sentinel value representing an invalid evaluation value. */
	static  constexpr  ft_t invalidFt = GameStateInfo::invalidFt;
	/** @brief Type used to identify a player. */
	using player_id_t = GameStateInfo::player_id_t;
	/** @brief Sentinel value representing an invalid player identifier. */
	static constexpr  player_id_t invalidPlayerId = GameStateInfo::invalidPlayerId;

	/**
	 * @brief Flags describing the state of a node during the search.
	 */
	enum class StatFlags : std::uint8_t
	{
		/** @brief No status flag is set. */
		None = 0,
		/** @brief Indicates that the node represents a terminal game state. */
		TerminalFlag = (1 << 0),
		/** @brief Indicates that the node has been solved. */
		SolvedFlag = (1 << 1)
	};
	 
	/**
	 * @brief Represents the outcome of a solved game state.
	 */
	enum class SolveResult : std::uint8_t
	{
		/** @brief The outcome has not been determined. */
		Unknown = 0,
		/** @brief The position is a loss. */
		Loss = (1 << 2),
		/** @brief The position is a draw. */
		Draw = (1 << 3),
		/** @brief The position is a win. */
		Win = (1 << 4)
	};

	/**
	 * @brief Stores the visit count and accumulated evaluation of a node.
	 */
	struct Stats
	{
		/** @brief Number of times the node has been visited. */
		std::uint32_t n = 0;
		/** @brief Accumulated evaluation value for the node. */
		ft_t w = 0;
	};

	/** @brief Alias for the node statistics type. */
	using stats_t = Stats;

	/**
	 * @brief Stores additional information associated with a node.
	 */
	struct Infos
	{
		/** @brief Player identifier associated with the node. */
		player_id_t playerId = invalidPlayerId;
		/** @brief Bitmask containing the node's status flags. */
		std::uint8_t flags = static_cast<std::uint8_t>(StatFlags::None);
	};

	/** @brief Alias for the node information type. */
	using infos_t = Infos;

	/**
	 * @brief Forward declaration of the MCTS search tree.
	 *
	 * @tparam T Game state type used by the search tree.
	 * @tparam simCountT Maximum number of simulation steps per rollout.
	 * @tparam CV Exploration coefficient used by the UCT selection policy.
	 * @tparam vlossT Virtual loss applied during parallel node selection.
	 */
	template<ValidGameStateT T, std::size_t simCountT, ft_t CV, ft_t vlossT >
	struct NodeTree;

	/**
	 * @brief Stores the data associated with all nodes in an MCTS tree.
	 *
	 * The node data is split into parallel vectors, each storing a specific
	 * property such as parent relationships, statistics, children, actions,
	 * and player information.
	 *
	 * @tparam T Game state type used by the search tree.
	 * @tparam simCountT Maximum number of simulation steps per rollout.
	 * @tparam CV Exploration coefficient used by the UCT selection policy.
	 * @tparam vlossT Virtual loss applied during parallel node selection.
	 */
	template<ValidGameStateT T, std::size_t simCountT, ft_t CV, ft_t vlossT >
	struct Area
	{
		/** @brief Game state type associated with this storage area. */
		using game_state_t = T;
		/** @brief Number of players supported by the game state. */
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		/** @brief Grants NodeTree access to the internal storage. */
		friend struct NodeTree<T,simCountT,CV,vlossT>;

		/**
		 * @brief Alias for the atomic address wrapper used by the search tree.
		 *
		 * @tparam atomicT Arithmetic type manipulated atomically.
		 */
		template<validAtomicT atomicT>
		using volatileAddr_t = threads::VolatileAddr<atomicT>;

		/** @brief Constructs an empty storage area. */
		Area() = default;
		/** @brief Copies the storage area. */
		Area(const Area&) = default;
		/** @brief Moves the storage area. */
		Area(Area&&) noexcept = default;
		/** @brief Copies another storage area into this one. */
		Area& operator=(const Area&) = default;
		/** @brief Moves another storage area into this one. */
		Area& operator=(Area&&) noexcept = default;
		/** @brief Destroys the storage area. */
		~Area() = default;

		/**
		 * @brief Creates a storage area with an initial capacity and size.
		 *
		 * @param maxSize Initial number of node slots to reserve and resize.
		 */
		Area(std::size_t maxSize)
		{
			ReserveVec(maxSize);
			ResizeVec(maxSize);
		}
		/**
		 * @brief Resets the number of allocated nodes.
		 *
		 * @tparam clearVector If true, clears the underlying vectors and
		 *                     resizes them to their existing statistics capacity.
		 */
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

		/**
		 * @brief Allocates a number of node slots without thread-safety guarantees.
		 *
		 * @param count Number of slots to allocate.
		 *
		 * @note The caller is responsible for ensuring that enough capacity is available.
		 */
		void Allocate(std::size_t count)
		{
			assert(CanAllocate(count) && "size is full");
			size += count;
		}

		/**
		 * @brief Attempts to allocate node slots atomically.
		 *
		 * Uses a compare-and-exchange loop to reserve a contiguous range
		 * without allowing concurrent threads to claim the same slots.
		 *
		 * @param count Number of slots to allocate.
		 * @param oldLast Receives the index of the first allocated slot.
		 * @return True if the allocation succeeds, false if there is insufficient capacity.
		 */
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

		/**
		 * @brief Checks whether the requested number of slots can be allocated.
		 *
		 * @param count Number of slots required.
		 * @return True if enough unused slots remain.
		 */
		[[nodiscard]] bool CanAllocate(std::size_t count) const 
		{
			return (parents.size() - size) >= count;
		}
		/**
		 * @brief Returns the number of currently allocated node slots.
		 *
		 * @return Number of allocated slots.
		 */
		[[nodiscard]] std::size_t Size() const
		{
			return size;
		}
		/**
		 * @brief Resets all stored data associated with a node.
		 *
		 * @param id Identifier of the node to clear.
		 */
		void ClearNode(node_id_t id)
		{
			parents[id] = {};
			stats[id] = {};
			children[id] = {};
			actions[id] = {};
			infos[id] = {};
		}
		/**
		 * @brief Copies all stored data from one node to another.
		 *
		 * @param src Source storage area.
		 * @param srcId Identifier of the source node.
		 * @param dstId Identifier of the destination node.
		 */
		void CopyNode(Area& src,node_id_t srcId,node_id_t dstId)
		{
			parents[dstId] = src.parents[srcId];
			stats[dstId] = src.stats[srcId];
			children[dstId] = src.children[srcId];
			actions[dstId] = src.actions[srcId];
			infos[dstId] = src.infos[srcId];
		}
	private:
		/**
		 * @brief Reserves storage capacity for all node data vectors.
		 *
		 * @param capacity Number of elements to reserve in each vector.
		 */
		void ReserveVec(std::size_t capacity)
		{
			parents.reserve(capacity);
			stats.reserve(capacity);
			children.reserve(capacity);
			actions.reserve(capacity);
			infos.reserve(capacity);
		}
		/** @brief Clears all underlying node data vectors. */
		void ClearVec()
		{
			parents.clear();
			stats.clear();
			children.clear();
			actions.clear();
			infos.clear();
		}
		/**
		 * @brief Resizes all underlying node data vectors.
		 *
		 * @param size_ New size applied to each vector.
		 */
		void ResizeVec(std::size_t size_)
		{
			parents.resize(size_);
			stats.resize(size_);
			children.resize(size_);
			actions.resize(size_);
			infos.resize(size_);
		}
		/** @brief Parent relationship data for every node. */
		container_t<node_t> parents = {};
		/** @brief Visit counts and accumulated evaluations for every node. */
		container_t<stats_t> stats = {};
		/** @brief Child range metadata for every node. */
		container_t<child_t> children = {};
		/** @brief Move associated with every node. */
		container_t<move_t> actions = {};
		/** @brief Player and status information for every node. */
		container_t<infos_t> infos = {};
		/** @brief Number of node slots currently allocated in this area. */
		std::size_t size = 0; 
	};

	 
	/**
	* @brief Implements a parallel Monte Carlo Tree Search (MCTS) algorithm.
	*
	* Manages the search tree, coordinates parallel exploration through
	* a worker thread pool, and uses the UCT selection policy to balance
	* exploration and exploitation.
	*
	* The tree supports node selection, expansion, simulation, and
	* backpropagation. It also preserves the explored subtree when advancing
	 * the root after a move has been played.
	*
	* @tparam T Game state type used by the search tree.
	* @tparam simCountT Maximum number of simulation steps per rollout.
	* @tparam CV Exploration coefficient used by the UCT selection policy.
	* @tparam vlossT Virtual loss applied during parallel node selection.
	*/
	template<ValidGameStateT T,std::size_t simCountT = 100,ft_t CV = std::numbers::sqrt2_v<ft_t>,ft_t vlossT = static_cast<ft_t>(1.0)>
	struct NodeTree
	{
		/** @brief Game state type used by the search tree. */
		using game_state_t = T;
		/** @brief Exploration coefficient used by the UCT selection policy. */
		static constexpr ft_t C = CV;
		/** @brief Virtual loss applied to nodes during parallel exploration. */
		static constexpr ft_t vLoss = vlossT;
		/** @brief Maximum number of simulation steps performed during a rollout. */
		static constexpr std::size_t maxSim = simCountT;
		/** @brief Storage type used for the nodes of the search tree. */
		using Area_t = Area <game_state_t,maxSim,C,vLoss> ;
		/** @brief Number of players supported by the game. */
		static constexpr player_id_t playerCount = game_state_t::GetPlayerCount();
		/** @brief Identifier of the root node. */
		static constexpr node_id_t root = static_cast<node_id_t>(0);
		/**
		 * @brief Alias for the atomic address wrapper used by the tree.
		 *
		 * @tparam atomicT Arithmetic type manipulated atomically.
		 */
		template<validAtomicT atomicT>
		using volatileAddr_t = threads::VolatileAddr<atomicT>;
		/**
		 * @brief Stores the data required by a worker thread.
		 *
		 * Each worker owns its game state, random generator, temporary move
		 * buffer, and simulation result buffer.
		 */
		struct ThreadContext
		{
			/** @brief Local game state used during tree exploration and simulation. */
			game_state_t state;
			/** @brief Random generator owned by this worker. */
			KTR::Random::default_bit_gen_type gen;
			/** @brief Temporary buffer used to store generated legal moves. */
			std::vector<move_id_t> moves;
			/** @brief Evaluation results for each player. */
			std::array<ft_t, playerCount> res{};
			/**
			 * @brief Initializes a worker context from a game state and random seed.
			 *
			 * @param s Initial game state copied into the worker context.
			 * @param seed Seed used to initialize the random generator.
			 */
			ThreadContext(const game_state_t& s, auto seed) : state(s), gen(seed) {}
		};
	public:
		/**
		 * @brief Creates and initializes an MCTS search tree.
		 *
		 * Allocates the two node storage areas, initializes the root node,
		 * and starts the worker pool used for parallel tree exploration.
		 *
		 * @param threadCount Number of worker threads.
		 * @param startState Initial game state represented by the root.
		 * @param maxSize Maximum number of node slots in each storage area.
		 * @param seed Initial seed used by the random generator.
		 */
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
		/** @brief Copy construction is disabled for the search tree. */
		NodeTree(const NodeTree& other) = delete;
		/** @brief Move construction is disabled for the search tree. */
		NodeTree(NodeTree&& other) noexcept = delete;
		/** @brief Destroys the search tree and its owned resources. */
		~NodeTree() = default;
		/** @brief Copy assignment is disabled for the search tree. */
		NodeTree& operator=(const NodeTree&) = delete;
		/** @brief Move assignment is disabled for the search tree. */
		NodeTree& operator=(NodeTree&& other) noexcept = delete;
	public:
		/** @brief Clock type used to measure search and update durations. */
		using clock_type = KTR::chrono::Clock<KTR::chrono::native_clock_type::high_resolution>;
		/**
		 * @brief Advances the search tree after a move has been played.
		 *
		 * Pauses the workers, searches for the child corresponding to the
		 * supplied move, updates the root through SwapTree, and resumes
		 * the workers.
		 *
		 * @tparam durT Duration type returned by the function.
		 * @param move Move played in the game.
		 * @return Time spent updating the tree, converted to durT.
		 */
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
		/**
		 * @brief Executes a batch of MCTS iterations for one worker.
		 *
		 * Each iteration resets the worker's game state, selects a node,
		 * expands it when possible, performs a simulation, evaluates the
		 * resulting state, and propagates the results through the tree.
		 *
		 * @param mctsPtr Pointer to the NodeTree instance.
		 * @param context Worker-local context used for the iterations.
		 */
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
		/**
		 * @brief Selects the best available action after a given time budget.
		 *
		 * Waits for the search duration minus the reserved margin, pauses
		 * the workers, retrieves the most visited child, advances the tree
		 * to that child, and resumes the workers.
		 *
		 * @tparam durT Duration type used for the time budget.
		 * @param duration Total time allocated for the search.
		 * @param margin Time reserved from the search budget.
		 * @return Selected move, or invalidMove if no child is available.
		 */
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
		/**
		 * @brief Returns the most visited child of a node.
		 *
		 * Selects the child with the highest visit count. If no valid child
		 * is found, the identifier of the current node is returned.
		 *
		 * @param current Identifier of the node whose children are examined.
		 * @return Identifier of the most visited child, or current if none exists.
		 */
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
		/**
		 * @brief Rebuilds the tree around a new root after a move.
		 *
		 * Applies the move to the stored root game state, switches the
		 * active and auxiliary storage areas, and copies the subtree
		 * rooted at the selected child into the new active area.
		 *
		 * @param newRoot Identifier of the child that becomes the new root.
		 * @param move Move applied to the stored root game state.
		 */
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
		 /**
		 * @brief Selects a node by traversing the tree according to the UCT policy.
		 *
		 * Starting from the specified node, repeatedly selects the child
		 * with the highest UCT score. Applies virtual loss to visited nodes
		 * to encourage parallel workers to explore different branches.
		 *
		 * A node is returned when it is newly visited, terminal, solved,
		 * or cannot be expanded further.
		 *
		 * @param context Worker context containing the current game state.
		 * @param current Identifier of the node from which selection starts.
		 * @return Identifier of the selected node.
		 */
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
		/**
		 * @brief Determines whether a selected node can be simulated.
		 *
		 * The root node is not directly simulated. Terminal and solved
		 * nodes are also excluded from further simulation.
		 *
		 * @param current Identifier of the selected node.
		 * @return True if the node can be expanded and simulated.
		 */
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
		/**
		 * @brief Performs a rollout from the selected node.
		 *
		 * Repeatedly plays simulated moves until the game reaches a terminal
		 * state or the simulation limit is reached. If the limit is reached
		 * without a terminal state, evaluates the resulting game state.
		 *
		 * @param context Worker context containing the game state and random generator.
		 * @param current Identifier of the selected node.
		 * @param maxSim Maximum number of simulation steps.
		 */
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
		/**
		 * @brief Propagates simulation results from a node to the root.
		 *
		 * Traverses the parent chain and updates each node's accumulated
		 * evaluation using the result associated with the player stored
		 * in that node's information.
		 *
		 * @param context Worker context containing the simulation results.
		 * @param current Identifier of the node from which propagation starts.
		 */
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
		/**
		 * @brief Attempts to generate and register the children of a node.
		 *
		 * Uses an atomic flag to ensure that only one worker performs
		 * the expansion. Legal moves are generated from the current game
		 * state, then allocated and stored as child nodes.
		 *
		 * @param context Worker context used to generate legal moves.
		 * @param parent Identifier of the node to expand.
		 * @return True if the children were successfully generated and registered.
		 */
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
		/** @brief Two storage areas used to alternate between tree generations. */
		std::array<Area_t, 2> m_areas;
		/** @brief Worker context used by the main thread. */
		ThreadContext m_context;
		/** @brief Copy of the current root game state used to initialize worker iterations. */
		game_state_t m_copyRootGameState;
		/** @brief Pointer to the currently active node storage area. */
		Area_t* m_current = nullptr;
		/** @brief Pointer to the auxiliary node storage area. */
		Area_t* m_other = nullptr;
		/** @brief Number of worker threads used for parallel exploration. */
		std::size_t m_threadCount;
		/** @brief Thread pool responsible for executing MCTS iterations. */
		std::unique_ptr<threads::WhileThreadPool<KTR::Meta::typelist<ThreadContext>, NodeTree::ExecuteLoop>> m_pool;
	};



}





#endif
