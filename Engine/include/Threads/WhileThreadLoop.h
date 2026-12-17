#ifndef WHILETREADLOOP_F
#define WHILETREADLOOP_F

#pragma once 
#include <cstddef>
#include <thread>
#include <atomic>
#include <vector>

#include "Threads/MyAtomic.h"
#include "KTR/Meta/KTR_TypeList.h"

namespace AI21::threads
{
	/**
	 * @brief Declares a thread pool that repeatedly executes a function.
	 *
	 * The function signature and its argument types are defined by the
	 * supplied type list and function pointer.
	 *
	 * @tparam T The type list describing the function arguments.
	 * @tparam fn The function executed by each worker thread.
	 */
	template<typename T, auto fn>
	struct WhileThreadPool;

	/**
	 * @brief Represents the paused or running state of a thread pool.
	 */
	enum class WTPState : std::uint8_t
	{
		False,
		True
	};

	/**
	 * @brief Specialization of WhileThreadPool for a KTR type list.
	 *
	 * Each worker thread repeatedly invokes the provided function with
	 * the shared object pointer and its corresponding arguments.
	 * The pool supports pausing, resuming, and stopping its workers.
	 *
	 * @tparam T The types of the function arguments.
	 * @tparam fn The function executed by each worker thread.
	 */
	template<typename... T, void(*fn)(void*, T&...)>
	struct WhileThreadPool<KTR::Meta::typelist<T...>, fn>
	{
		/**
		 * @brief Alias for a standard atomic type.
		 *
		 * @tparam TAtomic The type stored atomically.
		 */
		template<typename TAtomic>
		using atomic_t = std::atomic<TAtomic>;


		/**
		 * @brief Creates the thread pool and starts its worker threads.
		 *
		 * Each worker executes the supplied function repeatedly until
		 * the pool is paused or the worker receives a stop request.
		 *
		 * @param threadCount Number of worker threads to create.
		 * @param obj Pointer passed to the worker function.
		 * @param args Arguments passed to the worker function.
		 */
		WhileThreadPool(std::size_t threadCount, void* obj, T... args) : m_count(threadCount)
		{
			m_iteration.store(0);
			m_idle.store(0);

			for (std::size_t i = 0; i < m_count; ++i)
			{
				m_threads.emplace_back([this](std::stop_token st, void* obj, T... a) { Loop(st, obj, a...); }, obj, args...);
			}
		}
		/**
		 * @brief Stops the worker threads when the pool is destroyed.
		 */
		~WhileThreadPool()
		{
			Stop();
		}
		/**
		 * @brief Pauses the thread pool.
		 *
		 * Requests all workers to enter the idle state and waits until
		 * every worker has reported that it is idle.
		 */
		void Pause()
		{
			VolatileAddr<std::uint8_t> addr(&m_paused);
			addr.Store(static_cast<std::uint8_t>(WTPState::True));
			for (;;)
			{
				auto load = m_idle.load();
				if (load == m_count)
					break;
				m_idle.wait(load);
			}
		}
		/**
		 * @brief Resumes execution of the worker threads.
		 *
		 * Clears the paused state and increments the iteration counter
		 * to wake workers waiting for a change.
		 */
		void Resume()
		{
			VolatileAddr<std::uint8_t> addr(&m_paused);
			addr.Store(static_cast<std::uint8_t>(WTPState::False));
			m_iteration.fetch_add(1);
			m_iteration.notify_all();
		}
		/**
		 * @brief Requests all worker threads to stop.
		 *
		 * Clears the paused state and notifies workers waiting on the
		 * iteration counter so they can observe their stop requests.
		 */
		void Stop()
		{
			for (auto& t : m_threads)
				t.request_stop();

			VolatileAddr<std::uint8_t> addr(&m_paused);
			addr.Store(static_cast<std::uint8_t>(WTPState::False));
			m_iteration.fetch_add(1);
			m_iteration.notify_all();
		}
	private:
		/**
		 * @brief Runs the worker loop for a single thread.
		 *
		 * Repeatedly invokes the configured function while the pool is
		 * running. When paused, the worker increments the idle counter
		 * and waits for the iteration counter to change.
		 *
		 * @param st Stop token used to detect a stop request.
		 * @param obj Pointer forwarded to the configured function.
		 * @param args Arguments forwarded to the configured function.
		 */
		void Loop(const std::stop_token& st, void* obj, T... args)
		{

			while (!st.stop_requested())
			{
				auto pIteration = m_iteration.load();
				VolatileAddr<std::uint8_t> addr(&m_paused);
				while (!st.stop_requested() && addr.Load() == (static_cast<std::uint8_t>(WTPState::False)))
				{
					fn(obj, args...);
				}

				if (st.stop_requested())
					break;

				m_idle.fetch_add(1);
				m_idle.notify_one();

				m_iteration.wait(pIteration);

				m_idle.fetch_sub(1);

			}
		}
	private:
		/** @brief Indicates whether the worker threads are paused. */
		std::uint8_t m_paused = static_cast<std::uint8_t>(WTPState::False);
		/** @brief Number of worker threads currently in the idle state. */
		atomic_t<std::uint32_t> m_idle{ 0 };
		/** @brief Counter used to notify workers when the pool state changes. */
		atomic_t<std::uint32_t> m_iteration{ 0 };
		/** @brief Total number of worker threads managed by the pool. */
		std::size_t m_count = 0;
		/** @brief Worker threads owned by the pool. */
		std::vector<std::jthread> m_threads;
	};
}

#endif
