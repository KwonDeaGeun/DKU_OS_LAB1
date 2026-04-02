/*
 * DKU Operating System Lab (2026)
 * Lab1 (Scheduler Algorithm Simulator)
 * Student id : 
 * Student name :
 */

#include <string>
#include <stdio.h>
#include <iostream>
#include <queue>
#include <vector>
#include <algorithm>
#include <map>
#include "sched.h"

class FCFS : public Scheduler
{
private:
    std::queue<Job> ready_queue;

public:
    FCFS(std::queue<Job> jobs, double switch_overhead) : Scheduler(jobs, switch_overhead)
    {
        name = "FCFS";
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            ready_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        if (job_queue_.empty() && ready_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        if (current_job_.name == 0) {
            if (ready_queue.empty()) {
                current_time_ += 1.0;
                return 0; 
            }
            
            current_job_ = ready_queue.front();
            ready_queue.pop();

            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    ready_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        current_job_.remain_time -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class SPN : public Scheduler
{
private:
    struct CompareSPN {
        bool operator()(const Job& a, const Job& b) {
            if (a.service_time == b.service_time) {
                return a.arrival_time > b.arrival_time; 
            }
            return a.service_time > b.service_time;     
        }
    };
    std::priority_queue<Job, std::vector<Job>, CompareSPN> ready_queue;

public:
    SPN(std::queue<Job> jobs, double switch_overhead) : Scheduler(jobs, switch_overhead)
    {
        name = "SPN";
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            ready_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        if (job_queue_.empty() && ready_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        if (current_job_.name == 0) {
            if (ready_queue.empty()) {
                current_time_ += 1.0;
                return 0;
            }

            current_job_ = ready_queue.top();
            ready_queue.pop();

            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    ready_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        current_job_.remain_time -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class RR : public Scheduler
{
private:
    int time_slice_;
    int left_slice_;
    std::queue<Job> waiting_queue;

public:
    RR(std::queue<Job> jobs, double switch_overhead, int time_slice) : Scheduler(jobs, switch_overhead)
    {
        name = "RR_" + std::to_string(time_slice);
        time_slice_ = time_slice;
        left_slice_ = time_slice;
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            waiting_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        if (current_job_.name != 0 && left_slice_ == 0) {
            waiting_queue.push(current_job_);
            current_job_.name = 0;
        }

        if (job_queue_.empty() && waiting_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        if (current_job_.name == 0) {
            if (waiting_queue.empty()) {
                current_time_ += 1.0;
                return 0;
            }

            current_job_ = waiting_queue.front();
            waiting_queue.pop();

            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    waiting_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            left_slice_ = time_slice_;
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        current_job_.remain_time -= 1;
        left_slice_ -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class FeedBack : public Scheduler
{
private:
    std::queue<Job> queues[4];
    int time_quantums[4];
    int left_slice_;
    bool is_2i_;
    std::map<int, int> job_levels;

public:
    FeedBack(std::queue<Job> jobs, double switch_overhead, bool is_2i) : Scheduler(jobs, switch_overhead)
    {
        name = is_2i ? "FeedBack_2i" : "FeedBack_1";
        is_2i_ = is_2i;
        left_slice_ = 0;
        
        // 큐마다 할당된 Time Quantum 설정
        time_quantums[0] = 1;
        time_quantums[1] = is_2i ? 2 : 1;
        time_quantums[2] = is_2i ? 4 : 1;
        time_quantums[3] = is_2i ? 8 : 1;
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        // 1. 작업 완료 처리
        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        // 2. 새로 도착한 작업 항상 최상위 큐(Q0)에 삽입
        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            Job new_job = job_queue_.front();
            job_levels[new_job.name] = 0;
            queues[0].push(new_job);
            job_queue_.pop();
        }

        // 3. Time Slice 만료 처리 및 강등 예외 규칙 적용
        if (current_job_.name != 0 && left_slice_ == 0) {
            bool other_jobs_exist = false;
            for (int i = 0; i < 4; ++i) {
                if (!queues[i].empty()) {
                    other_jobs_exist = true;
                    break;
                }
            }

            if (other_jobs_exist) {
                // 다른 프로세스가 있으면 정상적으로 하위 큐로 강등 (최대 Q3까지만)
                int lvl = job_levels[current_job_.name];
                if (lvl < 3) {
                    lvl++;
                    job_levels[current_job_.name] = lvl; 
                }
                queues[lvl].push(current_job_);
                current_job_.name = 0;
            } else {
                // 대기 중인 다른 프로세스가 없으면 강등하지 않고 현재 큐의 시간을 다시 부여!
                left_slice_ = time_quantums[job_levels[current_job_.name]];
            }
        }

        // 4. 종료 조건 검사
        bool all_queues_empty = true;
        for (int i = 0; i < 4; ++i) {
            if (!queues[i].empty()) {
                all_queues_empty = false;
                break;
            }
        }

        if (job_queue_.empty() && all_queues_empty && current_job_.name == 0) {
            return -1;
        }

        // 5. 다음 실행할 작업 선택
        if (current_job_.name == 0) {
            int selected_lvl = -1;
            for (int i = 0; i < 4; ++i) {
                if (!queues[i].empty()) {
                    selected_lvl = i;
                    break;
                }
            }

            if (selected_lvl == -1) {
                current_time_ += 1.0;
                return 0; // CPU Idle
            }

            current_job_ = queues[selected_lvl].front();
            queues[selected_lvl].pop();

            // 문맥 교환 오버헤드 적용
            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    Job new_job = job_queue_.front();
                    job_levels[new_job.name] = 0;
                    queues[0].push(new_job);
                    job_queue_.pop();
                }
            }

            left_slice_ = time_quantums[selected_lvl];
            
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        // 6. 1초(Tick) 수행
        if (current_job_.name != 0) {
            current_job_.remain_time -= 1;
            left_slice_ -= 1;
        }
        current_time_ += 1.0;

        return current_job_.name;
    }
};
