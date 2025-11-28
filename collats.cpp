#include "collats.h"
#include <limits>
#include <algorithm>
#include <chrono>


const uint64_t BATCH_SIZE = 16384;

const uint64_t CACHE_LIMIT = 20000000;

Collats::Collats(QObject *parent) : QObject(parent)
{
    stopFlag.store(false);
}

void Collats::stop()
{
    stopFlag.store(true);
}

void Collats::prepareCache(uint64_t size) {
    if (cache.size() >= size) return;

    cache.assign(size, 0);

    for (uint64_t i = 2; i < size; ++i) {
        uint64_t n = i;
        uint16_t steps = 0;

        // Рахуємо, поки не впадемо в зону, яку вже прорахували (n < i)
        while (n != 1 && n >= i) {
            if ((n % 2) == 0) {
                n /= 2;
                steps++;
            } else {
                // n -> (3n+1)/2 (оптимізація: 2 кроки за раз)
                n = (n * 3 + 1) / 2;
                steps += 2;
            }
        }
        cache[i] = steps + cache[n];
    }
}

void Collats::process(uint64_t limit, int threadCount) {
    stopFlag.store(false);
    auto start = std::chrono::high_resolution_clock::now();

    uint64_t actualCacheSize = std::min(limit + 1, CACHE_LIMIT);
    prepareCache(actualCacheSize);

    std::atomic<uint64_t> nextBatchStart(1);
    CollatzResult finalResult;

    // Поріг для перевірки переповнення (uint64 max)
    const uint64_t MAX_VAL = std::numeric_limits<uint64_t>::max();
    const uint64_t THRESHOLD = (MAX_VAL - 1) / 3;

    std::vector<std::thread> threads;
    threads.reserve(threadCount);

    for (int i = 0; i < threadCount; ++i) {
        threads.emplace_back([&]() {
            CollatzResult localRes;
            // Кешуємо доступ до вектора для швидкості
            const uint16_t* cachePtr = cache.data();
            const uint64_t cacheMax = cache.size();

            while (!stopFlag.load(std::memory_order_relaxed)) {
                // Беремо пачку чисел
                uint64_t startNum = nextBatchStart.fetch_add(BATCH_SIZE, std::memory_order_relaxed);
                if (startNum > limit) break;

                uint64_t endNum = std::min(startNum + BATCH_SIZE, limit + 1);

                for (uint64_t n = startNum; n < endNum; ++n) {
                    uint64_t current = n;
                    uint64_t steps = 0;

                    while (current != 1) {
                        if (current < cacheMax) {
                            steps += cachePtr[current];
                            break;
                        }

                        if (current % 2 == 0) {
                            current /= 2;
                            steps++;
                        } else {
                            // Перевірка переповнення
                            if (current > THRESHOLD) {
                                localRes.isOverflow = true;
                                break;
                            }
                            // Оптимізація: (3n + 1) завжди парне, тому одразу ділимо на 2
                            // Це замінює дві ітерації однією
                            current = (current * 3 + 1) / 2;
                            steps += 2;
                        }
                    }

                    if (localRes.isOverflow) break;

                    if (steps > localRes.chainLength) {
                        localRes.chainLength = steps;
                        localRes.number = n;
                    }
                }

                if (localRes.isOverflow) break;
            }

            // Злиття результатів в кінці
            std::lock_guard<std::mutex> lock(resultMutex);
            if (localRes.isOverflow) {
                finalResult.isOverflow = true;
                stopFlag.store(true);
            } else if (!finalResult.isOverflow && localRes.chainLength > finalResult.chainLength) {
                finalResult.chainLength = localRes.chainLength;
                finalResult.number = localRes.number;
            }
        });
    }

    for (auto& t : threads) {
        if (t.joinable()) t.join();
    }

    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    if (finalResult.isOverflow) {
        emit finished(0, 0, duration, "Помилка: Переповнення пам'яті x64.");
    } else if (stopFlag.load() && !finalResult.isOverflow) {
        emit finished(finalResult.number, finalResult.chainLength, duration, "Зупинено користувачем.");
    } else {
        emit finished(finalResult.number, finalResult.chainLength, duration, "Розрахунок завершено.");
    }
}
