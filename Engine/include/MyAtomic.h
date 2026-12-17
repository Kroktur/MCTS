#ifndef MYATOMIC_F
#define MYATOMIC_F

#pragma once

#define NOMINMAX
#include <bit>
#include <cassert>
#include <type_traits>
#include <windows.h>

// no long double no bool and no wierd type
template<typename T>
concept validAtomicT = std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, long double> && sizeof(T) * 8 <= 64 && sizeof(T) * 8 >= 8;

namespace AI21::threads
{



	template<std::uint8_t N>
	struct LockType;

	template<>
	struct LockType<8>
	{
		using type = CHAR;
	};
	template<>
	struct LockType<16>
	{
		using type = SHORT;
	};
	template<>
	struct LockType<32>
	{
		using type = LONG;
	};
	template<>
	struct LockType<64>
	{
		using type = LONGLONG;
	};

	template<std::uint8_t N>
	using lock_type_t = LockType<N>::type;

	template<validAtomicT T>
	struct VolatileAddr
	{

		using under_t = T;
		using addr_type = lock_type_t<sizeof(T) * 8>;

		VolatileAddr() = default;
		VolatileAddr(volatile T* _addr) : m_addr(reinterpret_cast<volatile addr_type*>(_addr)) {}
		VolatileAddr& operator=(volatile T* _addr)
		{
			m_addr = reinterpret_cast<volatile addr_type*>(_addr);
			return *this;
		}
		VolatileAddr(const VolatileAddr&) = default;
		VolatileAddr(VolatileAddr&&) noexcept = default;
		VolatileAddr& operator=(const VolatileAddr&) = default;
		VolatileAddr& operator=(VolatileAddr&&) noexcept = default;
		~VolatileAddr() = default;

		under_t FetchAdd(under_t val)
		{
			if constexpr (std::is_integral_v<under_t>)
				return std::bit_cast<under_t>(VolatileAddr::FastAdd(m_addr, std::bit_cast<addr_type>(val)));
			else
			{
				addr_type previous = *m_addr;
				for (;;)
				{
					addr_type testVal = std::bit_cast<addr_type>(static_cast<under_t>(std::bit_cast<under_t>(previous) + val));
					addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
					if (result == previous)
						return std::bit_cast<under_t>(previous);
					previous = result;
				}
			}
		}
		under_t FetchSub(under_t val)
		{
			if constexpr (std::is_integral_v<under_t>)
				return std::bit_cast<under_t>(VolatileAddr::FastAdd(m_addr, std::bit_cast<addr_type>(static_cast<under_t>(static_cast<under_t>(0) - val))));
			else
			{
				addr_type previous = *m_addr;
				for (;;)
				{
					addr_type testVal = std::bit_cast<addr_type>(static_cast<under_t>(std::bit_cast<under_t>(previous) - val));
					addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
					if (result == previous)
						return std::bit_cast<under_t>(previous);
					previous = result;
				}
			}
		}
		under_t FetchMul(under_t val)
		{
			addr_type previous = *m_addr;
			for (;;)
			{
				addr_type testVal = std::bit_cast<addr_type>(static_cast<under_t>(std::bit_cast<under_t>(previous) * val));
				addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
				if (result == previous)
					return std::bit_cast<under_t>(previous);
				previous = result;
			}
		}
		under_t FetchDiv(under_t val)
		{
			assert(val != 0 && "can't divide by 0");
			addr_type previous = *m_addr;

			for (;;)
			{
				addr_type testVal = std::bit_cast<addr_type>(static_cast<under_t>(std::bit_cast<under_t>(previous) / val));
				addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
				if (result == previous)
					return std::bit_cast<under_t>(previous);
				previous = result;
			}
		}

		under_t FetchOr(under_t val)
		{
			addr_type previous = *m_addr;

			for (;;)
			{
				addr_type testVal = std::bit_cast<addr_type>(static_cast<under_t>(std::bit_cast<under_t>(previous) | val));
				addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
				if (result == previous)
					return std::bit_cast<under_t>(previous);
				previous = result;
			}
		}

		under_t Store(under_t val)
		{
			addr_type previous = *m_addr;
			for (;;)
			{
				addr_type testVal = std::bit_cast<addr_type>(val);
				addr_type result = VolatileAddr::CompareExchange(m_addr, testVal, previous);
				if (result == previous)
					return std::bit_cast<under_t>(previous);
				previous = result;
			}
		}

		[[nodiscard]] under_t Load()
		{
			return std::bit_cast<under_t>(VolatileAddr::CompareExchange(m_addr, 0, 0));
		}

		[[nodiscard]] under_t CompareExchange(under_t desired, under_t expected)
		{
			addr_type desired2 = std::bit_cast<addr_type>(desired);
			addr_type expected2 = std::bit_cast<addr_type>(expected);
			return std::bit_cast<under_t>(VolatileAddr::CompareExchange(m_addr, desired2, expected2));
		}
	private:
		[[nodiscard]] static addr_type CompareExchange(volatile addr_type* addr, addr_type desired, addr_type expected)
		{
			if constexpr (sizeof(under_t) * 8 == 8)
				return _InterlockedCompareExchange8(addr, desired, expected);
			else if constexpr (sizeof(under_t) * 8 == 16)
				return InterlockedCompareExchange16(addr, desired, expected);
			else if constexpr (sizeof(under_t) * 8 == 32)
				return InterlockedCompareExchange(addr, desired, expected);
			else
				return InterlockedCompareExchange64(addr, desired, expected);
		}
		[[nodiscard]] static addr_type FastAdd(volatile addr_type* addr, addr_type desired)
		{
			if constexpr (sizeof(under_t) * 8 == 8)
				return InterlockedExchangeAdd8(addr, desired);
			else if constexpr (sizeof(under_t) * 8 == 16)
				return InterlockedExchangeAdd16(addr, desired);
			else if constexpr (sizeof(under_t) * 8 == 32)
				return InterlockedExchangeAdd(addr, desired);
			else
				return InterlockedExchangeAdd64(addr, desired);
		}
		volatile addr_type* m_addr = nullptr;
	};
}


#endif
