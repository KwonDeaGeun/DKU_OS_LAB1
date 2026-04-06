/*
 * DKU Operating System Lab (2026)
 * Lab1 (Scheduler Algorithm Simulator)
 * Student id : 32220236
 * Student name : Kwon Daegeun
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
        // 문맥 교환(Context Switching) 여부를 파악하기 위해 이전 작업 저장
        int prev_job_name = current_job_.name;

        // 현재 실행 중인 작업이 끝났는지 확인 후 종료 처리
        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0; // CPU 유휴 상태로 변경
        }

        // 현재 시간(current_time_) 이전에 도착한 모든 작업을 Ready Queue로 이동
        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            ready_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        // 남은 작업이 아예 없으면 시뮬레이션 종료 (-1 반환)
        if (job_queue_.empty() && ready_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        // 현재 CPU가 비어있는 경우 새로운 작업 할당
        if (current_job_.name == 0) {
            // 큐에 대기 중인 작업이 없으면 시간만 1 증가시키고 Idle(0) 반환
            if (ready_queue.empty()) {
                current_time_ += 1.0;
                return 0; 
            }
            
            // Ready Queue에서 다음 작업 꺼내기 (FCFS: 먼저 온 순서대로)
            current_job_ = ready_queue.front();
            ready_queue.pop();

            // 이전 작업과 다른 작업이 CPU를 잡았다면 Context Switch Overhead 발생
            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_; // 오버헤드 시간 추가
                
                // 오버헤드가 흐르는 동안 새로 도착한 프로세스가 있는지 확인하고 큐에 삽입
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    ready_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            // 작업을 처음 시작하는 경우 최초 실행 시간 기록 (응답 시간 계산용)
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        // 현재 작업 실행: 남은 시간 감소 및 현재 시간 증가
        current_job_.remain_time -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class SPN : public Scheduler
{
private:
    // SPN (Shortest Process Next) 우선순위 비교 구조체
    struct CompareSPN {
        bool operator()(const Job& a, const Job& b) {
            // 서비스 시간이 같으면 먼저 도착한 프로세스 우선 (FCFS 방식)
            if (a.service_time == b.service_time) {
                return a.arrival_time > b.arrival_time; 
            }
            // 서비스 시간이 짧은 프로세스 우선
            return a.service_time > b.service_time;     
        }
    };
    // 서비스 시간을 기준으로 정렬되는 우선순위 큐
    std::priority_queue<Job, std::vector<Job>, CompareSPN> ready_queue;

public:
    SPN(std::queue<Job> jobs, double switch_overhead) : Scheduler(jobs, switch_overhead)
    {
        name = "SPN";
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        // 작업 완료 처리 (Non-preemptive이므로 끝날 때까지 뺏기지 않음)
        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        // 현재 시간 기준 도착한 작업들을 우선순위 큐에 삽입
        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            ready_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        // 종료 조건 검사
        if (job_queue_.empty() && ready_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        // CPU가 비었을 때 새 작업 할당
        if (current_job_.name == 0) {
            if (ready_queue.empty()) {
                current_time_ += 1.0;
                return 0;
            }

            // 우선순위 큐(서비스 시간이 가장 짧은 작업)에서 top을 꺼냄
            current_job_ = ready_queue.top();
            ready_queue.pop();

            // 문맥 교환 오버헤드 처리
            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    ready_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            // 최초 실행 시간 기록
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        // 1단위 시간 실행
        current_job_.remain_time -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class RR : public Scheduler
{
private:
    int time_slice_; // 설정된 타임 퀀텀
    int left_slice_; // 현재 작업에 남은 타임 퀀텀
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

        // 1. 프로세스 완료 처리
        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        // 2. 새로 도착한 프로세스를 큐에 추가
        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            waiting_queue.push(job_queue_.front());
            job_queue_.pop();
        }

        // 3. 타임 슬라이스를 모두 소모한 프로세스 강제 교체 (Preemption)
        if (current_job_.name != 0 && left_slice_ == 0) {
            waiting_queue.push(current_job_); // 대기 큐 맨 뒤로 다시 삽입
            current_job_.name = 0;            // CPU 반환
        }

        // 4. 시뮬레이션 종료 조건
        if (job_queue_.empty() && waiting_queue.empty() && current_job_.name == 0) {
            return -1;
        }

        // 5. 새 프로세스 스케줄링
        if (current_job_.name == 0) {
            if (waiting_queue.empty()) {
                current_time_ += 1.0;
                return 0;
            }

            current_job_ = waiting_queue.front();
            waiting_queue.pop();

            // 문맥 교환 시 오버헤드 시간 반영 및 대기 큐 업데이트
            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    waiting_queue.push(job_queue_.front());
                    job_queue_.pop();
                }
            }

            // 새 작업이므로 타임 슬라이스 초기화
            left_slice_ = time_slice_;
            
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        // 실행 및 시간, 타임 슬라이스 감소
        current_job_.remain_time -= 1;
        left_slice_ -= 1;
        current_time_ += 1.0;

        return current_job_.name;
    }
};

class FeedBack : public Scheduler
{
private:
    std::queue<Job> queues[4]; // 4개의 우선순위 큐 배열 (0이 가장 높음)
    int time_quantums[4];      // 각 큐 레벨별 타임 퀀텀
    int left_slice_;
    bool is_2i_;
    std::map<int, int> job_levels; // 각 프로세스의 현재 큐 레벨 추적용 맵

public:
    FeedBack(std::queue<Job> jobs, double switch_overhead, bool is_2i) : Scheduler(jobs, switch_overhead)
    {
        name = is_2i ? "FeedBack_2i" : "FeedBack_1";
        is_2i_ = is_2i;
        left_slice_ = 0;
        
        // is_2i 플래그에 따라 타임 퀀텀을 q=1로 고정할지, 2^i로 늘릴지 결정
        time_quantums[0] = 1;
        time_quantums[1] = is_2i ? 2 : 1;
        time_quantums[2] = is_2i ? 4 : 1;
        time_quantums[3] = is_2i ? 8 : 1;
    }

    int run() override
    {
        int prev_job_name = current_job_.name;

        // 작업 완료 처리
        if (current_job_.name != 0 && current_job_.remain_time == 0) {
            current_job_.completion_time = current_time_;
            end_jobs_.push_back(current_job_);
            current_job_.name = 0;
        }

        // 새로 도착한 프로세스는 무조건 최상위(0번) 큐에 삽입
        while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
            Job new_job = job_queue_.front();
            job_levels[new_job.name] = 0;
            queues[0].push(new_job);
            job_queue_.pop();
        }

        // 타임 슬라이스 소진 시 강제 교체 로직
        if (current_job_.name != 0 && left_slice_ == 0) {
            // 다른 큐에 대기 중인 프로세스가 있는지 확인
            bool other_jobs_exist = false;
            for (int i = 0; i < 4; ++i) {
                if (!queues[i].empty()) {
                    other_jobs_exist = true;
                    break;
                }
            }

            // 대기 중인 다른 작업이 있다면 현재 프로세스는 하위 큐로 강등
            if (other_jobs_exist) {
                int lvl = job_levels[current_job_.name];
                if (lvl < 3) {
                    lvl++;
                    job_levels[current_job_.name] = lvl; // 레벨 3 까지만 강등 (마지막 큐는 RR처럼 동작)
                }
                queues[lvl].push(current_job_);
                current_job_.name = 0;
            } else {
                // 혼자 남았다면 강등 없이 다시 현재 레벨의 타임 퀀텀 충전
                left_slice_ = time_quantums[job_levels[current_job_.name]];
            }
        }

        // 모든 큐가 비어있는지 검사
        bool all_queues_empty = true;
        for (int i = 0; i < 4; ++i) {
            if (!queues[i].empty()) {
                all_queues_empty = false;
                break;
            }
        }

        // 시뮬레이션 종료
        if (job_queue_.empty() && all_queues_empty && current_job_.name == 0) {
            return -1;
        }

        // 새 작업 스케줄링
        if (current_job_.name == 0) {
            // 최상위 우선순위 큐부터 탐색하여 가장 먼저 발견된 큐의 작업 선택
            int selected_lvl = -1;
            for (int i = 0; i < 4; ++i) {
                if (!queues[i].empty()) {
                    selected_lvl = i;
                    break;
                }
            }

            if (selected_lvl == -1) {
                current_time_ += 1.0;
                return 0;
            }

            current_job_ = queues[selected_lvl].front();
            queues[selected_lvl].pop();

            // 문맥 교환 처리 (오버헤드 시간 반영 시 최상위 큐에 신규 프로세스 유입 처리)
            if (prev_job_name != current_job_.name && prev_job_name != 0) {
                current_time_ += switch_time_;
                while (!job_queue_.empty() && job_queue_.front().arrival_time <= current_time_) {
                    Job new_job = job_queue_.front();
                    job_levels[new_job.name] = 0;
                    queues[0].push(new_job);
                    job_queue_.pop();
                }
            }

            // 선택된 큐 레벨에 맞는 타임 퀀텀 부여
            left_slice_ = time_quantums[selected_lvl];
            
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }
        }

        // CPU 실행
        if (current_job_.name != 0) {
            current_job_.remain_time -= 1;
            left_slice_ -= 1;
        }
        current_time_ += 1.0;

        return current_job_.name;
    }
};
