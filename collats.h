#ifndef COLLATS_H
#define COLLATS_H

#include <QObject>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>

struct CollatzResult {
    uint64_t number = 0;
    uint64_t chainLength = 0;
    bool isOverflow = false;
};

class Collats : public QObject
{
    Q_OBJECT
public:
    explicit Collats(QObject *parent = nullptr);
    void stop();

public slots:
    void process(uint64_t limit, int threadCount);

signals:
    void finished(uint64_t number, uint64_t steps, long long timeMs, QString msg);

private:
    std::atomic<bool> stopFlag;
    std::mutex resultMutex;


    std::vector<uint16_t> cache;

    void prepareCache(uint64_t size);
};

#endif // COLLATS_H
