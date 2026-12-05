#include <chrono>
#include <concepts>
#include <functional>

template <std::invocable F>
auto measure(F&& fn)
{
    using namespace std::chrono;

    auto start = steady_clock::now();

    if constexpr (std::same_as<std::invoke_result_t<F>, void>) {
        std::invoke(std::forward<F>(fn));
        auto end = steady_clock::now();

        return duration<double, std::milli>(end - start).count();
    } else {
        auto result = std::invoke(std::forward<F>(fn));
        auto end = steady_clock::now();

        return std::pair{
            std::move(result),
            duration<double, std::milli>(end - start).count()
        };
    }
}
