#ifndef WHILETREADLOOP_F
#define WHILETREADLOOP_F

#pragma once 
#include <cstddef>
#include <thread>
#include <atomic>
#include <vector>
#include "KTR/Meta/KTR_TypeList.h"

namespace AI21::threads
{
	template<typename T, auto fn>
	struct WhileThreadPool;

	enum class WTPState : std::uint8_t
	{
		False,
		True
	};

	template<typename... T, void(*fn)(void*, T&...)>
	struct WhileThreadPool<KTR::Meta::typelist<T...>, fn>
	{
		template<typename TAtomic>
		using atomic_t = std::atomic<TAtomic>;


		WhileThreadPool(std::size_t threadCount, void* obj, T... args) : m_count(threadCount)
		{
			m_iteration.store(0);
			m_idle.store(0);

			for (std::size_t i = 0; i < m_count; ++i)
			{
				m_threads.emplace_back([this](std::stop_token st, void* obj, T... a) { Loop(st, obj, a...); }, obj, args...);
			}
		}
		~WhileThreadPool()
		{
			Stop();
		}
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
		void Resume()
		{
			VolatileAddr<std::uint8_t> addr(&m_paused);
			addr.Store(static_cast<std::uint8_t>(WTPState::False));
			m_iteration.fetch_add(1);
			m_iteration.notify_all();
		}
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

		std::uint8_t m_paused = static_cast<std::uint8_t>(WTPState::False);
		atomic_t<std::uint32_t> m_idle{ 0 };
		atomic_t<std::uint32_t> m_iteration{ 0 };
		std::size_t m_count = 0;
		std::vector<std::jthread> m_threads;
	};
}

#endif
