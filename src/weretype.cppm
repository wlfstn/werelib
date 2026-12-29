module;

#include <array>
#include <cstddef>
#include <cstdint>
#include <concepts>
#include <limits>
#include <string>
#include <string_view>
#include <ranges>
#include <expected>
#include <span>
#include <utility>

export module weretype;

export {

	// [DATA ALIASES]
	using byte = std::byte;
	
	using u8 = std::uint8_t;
	using u16 = std::uint16_t;
	using u32 = std::uint32_t;
	using u64 = std::uint64_t;

	using i8 = std::int8_t;
	using i16 = std::int16_t;
	using i32 = std::int32_t;
	using i64 = std::int64_t;
	
	// Awaiting <stdfloat> std::float32_t & std::float64_t implementation
	using f32 = float;
	using f64 = double;
	static_assert(sizeof(f32) * CHAR_BIT == 32);
	static_assert(sizeof(f64) * CHAR_BIT == 64);

	using usize = std::size_t;
	using isize = std::intptr_t;
	using void_ptr = void*;

	using s8 = std::u8string;
	using s16 = std::u16string;
	using s32 = std::u32string;

	using sv8 = std::u8string_view;
	using sv16 = std::u16string_view;
	using sv32 = std::u32string_view;
	
	constexpr auto bytewidth = std::numeric_limits<unsigned char>::digits;

	// as<T>(V) -- static_cast alias at compile time
	template <typename ToType, typename From>
	[[nodiscard]] constexpr
	ToType as(From&& value)
		noexcept(noexcept(static_cast<ToType>(std::forward<From>(value)))) {
		return static_cast<ToType>(std::forward<From>(value));
	}

	// raw<T>(V) -- runtime reinterpret_cast alias
	template <typename ToType, typename From>
	[[nodiscard]] constexpr
	ToType raw(From&& value) {
		return reinterpret_cast<ToType>(value);
	}

	// u8span() -- reads anything as a std::span<const u8>
	template<class T>
	concept byteRange = std::ranges::contiguous_range<const T> && std::ranges::sized_range<const T>;

	template<byteRange T>
	[[nodiscard]]
	auto u8span(const T& input)
		-> std::span<const u8> {
		using Elem = std::ranges::range_value_t<T>;

		return {
			raw<const u8*>(std::ranges::data(input)),
			std::ranges::size(input) * sizeof(Elem)
		};
	}
}


export namespace were {

	template<typename T>
	struct memsize {
		static constexpr auto bytes = sizeof(T);
		static constexpr auto bits =  bytes * bytewidth;
	};

	template<typename T>
	concept integer = std::integral<T> && !std::same_as<T, bool>;

	template<integer T>
	struct numeric {
		static constexpr T min = std::numeric_limits<T>::min();
		static constexpr T max = std::numeric_limits<T>::max();
		static consteval u64 cardinality() requires (memsize<T>::bits < 64) {
			return u64{1} << memsize<T>::bits;
		}
	};

	// Default for std::expected<T,E>
	template <typename T = void, typename E = std::string>
	using result = std::expected<T, E>;

	// thru(count) -- indices from zero up to, but excluding, count.
	[[nodiscard]] constexpr
	auto thru(std::size_t count) noexcept {
		return std::views::iota(0uz, count);
	}

	// thru(R) -- Enumerate View -- wrapper for std::views::enumerate
	#if !defined(__cpp_lib_ranges_enumerate) && defined(__cpp_lib_ranges_zip)
		template <std::ranges::viewable_range R>
		constexpr auto thru(R&& range) {
			return std::views::zip(std::views::iota(0uz), std::forward<R>(range));
		}
	#else
		// Standard C++ implementation
		template <std::ranges::viewable_range R>
		constexpr auto thru(R&& range) {
			return std::views::enumerate(std::forward<R>(range));
		}
	#endif

	template<typename T, std::size_t N>
	struct ring {
		static_assert(N > 0);

		std::array<T, N> data{};
		std::size_t next{};

		template<typename U>
		void push(U&& value) {
			data[next] = std::forward<U>(value);
			next = (next + 1) % N;   
		}
	};

	template<typename T, usize N>
	class static_vector {
		std::array<T, N> storage{};
		usize occupied{};

	public:
		[[nodiscard]] constexpr auto size() const noexcept { return occupied; }
		[[nodiscard]] static constexpr auto capacity() noexcept { return N; }
		[[nodiscard]] constexpr auto empty() const noexcept { return occupied == 0; }
		[[nodiscard]] constexpr auto full() const noexcept { return occupied == N; }

		[[nodiscard]] constexpr auto data(this auto& self) noexcept {
			return self.storage.data();
		}

		[[nodiscard]] constexpr auto begin(this auto& self) noexcept {
			return self.data();
		}

		[[nodiscard]] constexpr auto end(this auto& self) noexcept {
			return self.data() + self.occupied;
		}

		[[nodiscard]] constexpr auto& operator[](this auto& self, usize index) noexcept {
			return self.storage[index];
		}

		constexpr void push_back(const T& value) {
			if (full()) [[unlikely]] throw std::length_error{"were::static_vector capacity exceeded"};
			storage[occupied] = value;
			++occupied;
		}

		// All elements stay alive. Only the active range changes.
		constexpr void pop_back() noexcept {
			if (occupied) --occupied;
		}

		constexpr void clear() noexcept { occupied = 0; }
	};
}
