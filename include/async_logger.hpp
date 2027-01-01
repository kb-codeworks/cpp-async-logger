#pragma once
#include <condition_variable>
#include <cstddef>
#include <mutex>
#include <ostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
class AsyncLogger {
    std::ostream& sink_;
    std::size_t capacity_;
    std::mutex mutex_, join_mutex_;
    std::condition_variable ready_, space_;
    std::queue<std::string> queue_;
    bool closed_ = false, failed_ = false;
    std::thread worker_;
    void consume() noexcept {
        try {
            for (;;) {
                std::string line;
                {
                    std::unique_lock<std::mutex> lock(mutex_);
                    ready_.wait(lock,[this]{ return closed_ || !queue_.empty(); });
                    if(queue_.empty()) break;
                    line=std::move(queue_.front()); queue_.pop();
                }
                space_.notify_one();
                sink_ << line << '\n';
                if(!sink_) throw std::runtime_error("sink failure");
            }
            sink_.flush();
            if(!sink_) throw std::runtime_error("flush failure");
        } catch (...) {
            { std::lock_guard<std::mutex> lock(mutex_); failed_=closed_=true; }
            space_.notify_all();
        }
    }
public:
    explicit AsyncLogger(std::ostream& sink, std::size_t capacity=128)
        : sink_(sink), capacity_(capacity) {
        if(!capacity_) throw std::invalid_argument("capacity must be positive");
        worker_=std::thread([this]{ consume(); });
    }
    ~AsyncLogger(){ close(); }
    AsyncLogger(const AsyncLogger&)=delete;
    AsyncLogger& operator=(const AsyncLogger&)=delete;
    bool log(std::string line){
        if(line.find_first_of("\r\n")!=std::string::npos)
            throw std::invalid_argument("log entry must be a single line");
        {
            std::unique_lock<std::mutex> lock(mutex_);
            space_.wait(lock,[this]{return closed_ || queue_.size()<capacity_;});
            if(closed_) return false;
            queue_.push(std::move(line));
        }
        ready_.notify_one(); return true;
    }
    bool close(){
        std::lock_guard<std::mutex> joining(join_mutex_);
        { std::lock_guard<std::mutex> lock(mutex_); closed_=true; }
        ready_.notify_all(); space_.notify_all();
        if(worker_.joinable()) worker_.join();
        std::lock_guard<std::mutex> lock(mutex_); return !failed_;
    }
};
