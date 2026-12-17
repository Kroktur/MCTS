
#ifndef MYATOMIC_F
#define MYATOMIC_F

#pragma once

#define NOMINMAX
#include <bit>
#include <cassert>
#include <type_traits>
#include <windows.h>



/**
 * @brief Defines the types supported by the custom atomic operations.
 *
 * Only arithmetic types are accepted, excluding bool and long double.
 * The type must also have a size between 8 and 64 bits.
 *
 * @tparam T Type to validate.
 */
template<typename T>
concept validAtomicT = std::is_arithmetic_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, long double> && sizeof(T) * 8 <= 64 && sizeof(T) * 8 >= 8;

namespace AI21::threads
{


	/**
	 * @brief Maps a bit width to the corresponding Windows interlocked type.
	 *
	 * This mapping ensures that the underlying type used by the interlocked
	 * operations matches the size of the managed value.
	 *
	 * @tparam N Bit width.
	 */
	template<std::uint8_t N>
	struct LockType;

	/**
	* @brief Windows interlocked type for 8-bit values.
	*/
	template<>
	struct LockType<8>
	{
		using type = CHAR;
	};
	/**
	* @brief Windows interlocked type for 16-bit values.
	*/
	template<>
	struct LockType<16>
	{
		using type = SHORT;
	};
	/**
	* @brief Windows interlocked type for 32-bit values.
	*/
	template<>
	struct LockType<32>
	{
		using type = LONG;
	};
	/**
	* @brief Windows interlocked type for 64-bit values.
	*/
	template<>
	struct LockType<64>
	{
		using type = LONGLONG;
	};
	/**
	* @brief Retrieves the Windows interlocked type associated with a bit width.
	*
	* @tparam N Bit width.
	*/
	template<std::uint8_t N>
	using lock_type_t = LockType<N>::type;
	/**
	* @brief Provides atomic operations on a volatile arithmetic value.
	*
	* VolatileAddr acts as a wrapper around a volatile memory address and
	* performs atomic operations through Windows interlocked primitives.
	*
	* Integral types use dedicated interlocked operations where available,
	* while other arithmetic types rely on a compare-and-exchange loop.
	*
	* @tparam T Arithmetic type managed by the wrapper.
	*/
	template<validAtomicT T>
	struct VolatileAddr
	{

		/**
		* @brief Original value type managed by this wrapper.
		*/
		using under_t = T;
		/**
		 * @brief Underlying type used by Windows interlocked operations.
		 */
		using addr_type = lock_type_t<sizeof(T) * 8>;

		/**
		 * @brief Constructs an empty address wrapper.
		 */
		VolatileAddr() = default;
		/**
		 * @brief Constructs a wrapper from a volatile memory address.
		 *
		 * @param _addr Address of the value to manage.
		 */
		VolatileAddr(volatile T* _addr) : m_addr(reinterpret_cast<volatile addr_type*>(_addr)) {}
		/**
		 * @brief Assigns a new volatile memory address to the wrapper.
		 *
		 * @param _addr Address of the value to manage.
		 * @return Reference to this wrapper.
		 */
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

		/**
		 * @brief Atomically adds a value and retrieves the previous value.
		 *
		 * Integral types use the dedicated Windows interlocked addition
		 * primitive. Other arithmetic types use a compare-and-exchange loop.
		 *
		 * @param val Value to add.
		 * @return Value stored before the addition.
		 */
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
		/**
		 * @brief Atomically subtracts a value and retrieves the previous value.
		 *
		 * Integral types use an interlocked addition with the negated operand.
		 * Other arithmetic types use a compare-and-exchange loop.
		 *
		 * @param val Value to subtract.
		 * @return Value stored before the subtraction.
		 */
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
		/**
		 * @brief Atomically multiplies the stored value by a given operand.
		 *
		 * The operation is implemented using a compare-and-exchange loop.
		 *
		 * @param val Multiplication operand.
		 * @return Value stored before the multiplication.
		 */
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
		/**
		 * @brief Atomically divides the stored value by a given operand.
		 *
		 * The operation is implemented using a compare-and-exchange loop.
		 *
		 * @param val Division operand. Must not be zero.
		 * @return Value stored before the division.
		 */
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

		/**
		 * @brief Atomically applies a bitwise OR operation to the stored value.
		 *
		 * The operation is implemented using a compare-and-exchange loop.
		 *
		 * @param val Value whose bits are combined with the stored value.
		 * @return Value stored before the operation.
		 */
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
		/**
		 * @brief Atomically replaces the stored value.
		 *
		 * The replacement is performed using a compare-and-exchange loop.
		 *
		 * @param val New value to store.
		 * @return Value stored before the replacement.
		 */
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
		/**
		 * @brief Atomically retrieves the currently stored value.
		 *
		 * Uses compare-and-exchange with identical expected and desired values
		 * to obtain the current value without intentionally modifying it.
		 *
		 * @return Current stored value.
		 */
		[[nodiscard]] under_t Load()
		{
			return std::bit_cast<under_t>(VolatileAddr::CompareExchange(m_addr, 0, 0));
		}
		/**
		 * @brief Atomically compares the stored value and conditionally replaces it.
		 *
		 * If the current value matches the expected value, the desired value
		 * is stored. Otherwise, the current value remains unchanged.
		 *
		 * @param desired Value to store when the comparison succeeds.
		 * @param expected Value expected to be currently stored.
		 * @return Value observed before the compare-and-exchange operation.
		 */
		[[nodiscard]] under_t CompareExchange(under_t desired, under_t expected)
		{
			addr_type desired2 = std::bit_cast<addr_type>(desired);
			addr_type expected2 = std::bit_cast<addr_type>(expected);
			return std::bit_cast<under_t>(VolatileAddr::CompareExchange(m_addr, desired2, expected2));
		}
	private:
		/**
		 * @brief Performs an atomic compare-and-exchange operation.
		 *
		 * Selects the appropriate Windows interlocked primitive according
		 * to the size of the managed value.
		 *
		 * @param addr Address of the value to operate on.
		 * @param desired New value to store if the comparison succeeds.
		 * @param expected Expected current value.
		 * @return Value observed before the operation.
		 */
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
		/**
		 * @brief Performs an atomic addition and retrieves the previous value.
		 *
		 * Selects the appropriate Windows interlocked addition primitive
		 * according to the size of the managed value.
		 *
		 * @param addr Address of the value to operate on.
		 * @param desired Value to add.
		 * @return Value stored before the addition.
		 */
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
		/**
		 * @brief Pointer to the volatile value managed by this wrapper.
		 */
		volatile addr_type* m_addr = nullptr;
	};
}


#endif
