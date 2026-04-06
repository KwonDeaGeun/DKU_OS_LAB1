/*
*	DKU Operating System Lab (2026)
*	    Lab1 (Scheduler Algorithm Simulator Bonus)
*	    Student id : 
*	    Student name : 
*	    Date : 
*	    Contents : Implementation of Lottery and Stride scheduling algorithms
*/

#include <string>
#include <stdio.h>
#include <iostream>
#include <queue>
#include <algorithm>
#include <random>
#include <unordered_map>
#include "sched.h"


class Lottery : public Scheduler {
    private:
        std::mt19937 gen;
        
    public:
        Lottery(std::list<Job> jobs, double switch_overhead) : Scheduler(jobs, switch_overhead) {
            name = "Lottery";
            // 난수 생성기 초기화
            uint seed = 10; // seed 값 수정 금지
            gen = std::mt19937(seed);
        }

        int getRandomNumber(int min, int max) {
            std::uniform_int_distribution<int> dist(min, max);
            return dist(gen);
        }

        int run() override {
            int prev_job_name = current_job_.name;

            // 1. 종료 조건: 큐가 비어있고 현재 작업도 완료됨
            if (job_list_.empty() && (current_job_.name == 0 || current_job_.remain_time <= 0)) {
                return -1;
            }

            // 2. 현재 시간에 도착해 있는 작업들 탐색 및 총 활성 티켓 계산
            // (job_list_가 이미 티켓 순으로 정렬되어 있으므로 이 순서를 절대 유지해야 함)
            int active_tickets = 0;
            std::vector<std::list<Job>::iterator> ready_jobs;
            
            for (auto it = job_list_.begin(); it != job_list_.end(); ++it) {
                if (it->arrival_time <= current_time_) {
                    ready_jobs.push_back(it);
                    active_tickets += it->tickets;
                }
            }

            // 3. 실행할 작업이 없는 경우 (Idle)
            if (ready_jobs.empty()) {
                current_time_ += 1.0;
                current_job_.name = 0;
                return 0; 
            }

            // 4. Lottery 스케줄링 로직 (승자 선택)
            int max_val = (active_tickets > 0) ? active_tickets - 1 : 0;
            int winner_ticket = getRandomNumber(0, max_val);
            
            int counter = 0;
            auto winner_it = ready_jobs.front();
            for (auto it : ready_jobs) {
                counter += it->tickets;
                if (counter > winner_ticket) {
                    winner_it = it;
                    break;
                }
            }

            int next_job_name = winner_it->name;

            // 5. Context Switch 오버헤드 처리
            if (prev_job_name != 0 && prev_job_name != next_job_name) {
                current_time_ += switch_time_;
            }

            // 6. 작업 상태 업데이트
            current_job_ = *winner_it;

            // 첫 실행인 경우 시간 기록
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
                winner_it->first_run_time = current_time_;
            }

            // 7. 1초(tick) 동안 실행
            current_time_ += 1.0;
            current_job_.remain_time -= 1;
            winner_it->remain_time -= 1;

            // 8. 작업 완료 처리
            if (current_job_.remain_time <= 0) {
                current_job_.completion_time = current_time_;
                end_jobs_.push_back(current_job_);
                job_list_.erase(winner_it);
                // [중요] 완료되었더라도 current_job_.name = 0을 하지 않아야 
                // 다음 틱에서 연속된 다른 프로세스로 넘어갈 때 오버헤드가 정상 발생함
            } else {
                // 완료되지 않았다면 원본 리스트에 변경된 시간 반영
                *winner_it = current_job_;
            }

            return current_job_.name;
        }
};

class Stride : public Scheduler {
    private:
        std::unordered_map<int, int> pass_map;  
        std::unordered_map<int, int> stride_map;  
        const int BIG_NUMBER = 10000; 
        std::list<Job> ready_queue_; // 명시적인 Ready Queue 운용

    public:
        Stride(std::list<Job> jobs, double switch_overhead) : Scheduler(jobs, switch_overhead) {
            name = "Stride";
            for (auto &job : job_list_) {
                stride_map[job.name] = BIG_NUMBER / job.tickets;
                pass_map[job.name] = 0; // 도착 시점에 관계없이 초기 pass는 0으로 설정
            }
        }

        int run() override {
            int prev_job_name = current_job_.name;

            // 1. 현재 시간에 도착한 프로세스들을 job_list_에서 ready_queue_로 이동
            for (auto it = job_list_.begin(); it != job_list_.end(); ) {
                if (it->arrival_time <= current_time_) {
                    ready_queue_.push_back(*it);
                    it = job_list_.erase(it);
                } else {
                    ++it;
                }
            }

            // 2. 이전 틱에서 실행되던 작업이 아직 끝나지 않았다면 ready_queue_로 복귀
            if (current_job_.name != 0 && current_job_.remain_time > 0) {
                ready_queue_.push_back(current_job_);
            }

            // 3. 종료 조건
            if (job_list_.empty() && ready_queue_.empty() && (current_job_.name == 0 || current_job_.remain_time <= 0)) {
                return -1;
            }

            // 4. 실행할 작업이 없는 경우 (Idle)
            if (ready_queue_.empty()) {
                current_time_ += 1.0;
                current_job_.name = 0; // CPU Idle 상태 명시
                return 0;
            }

            // 5. Stride 스케줄링 로직 (최소 pass 값 선택)
            auto winner_it = ready_queue_.begin();
            int min_pass = pass_map[winner_it->name];

            for (auto it = ready_queue_.begin(); it != ready_queue_.end(); ++it) {
                int p = pass_map[it->name];
                if (p < min_pass) {
                    min_pass = p;
                    winner_it = it;
                }
            }

            int next_job_name = winner_it->name;

            // 6. Context Switch 오버헤드 처리
            if (prev_job_name != 0 && prev_job_name != next_job_name) {
                current_time_ += switch_time_;
                
                // [중요] 오버헤드 시간 동안 추가로 도착한 프로세스들을 놓치지 않고 Ready Queue에 삽입
                for (auto it = job_list_.begin(); it != job_list_.end(); ) {
                    if (it->arrival_time <= current_time_) {
                        ready_queue_.push_back(*it);
                        it = job_list_.erase(it);
                    } else {
                        ++it;
                    }
                }
            }

            // 7. 다음 실행할 작업 상태 업데이트
            current_job_ = *winner_it;
            ready_queue_.erase(winner_it);

            // 첫 실행인 경우 시간 기록
            if (current_job_.remain_time == current_job_.service_time) {
                current_job_.first_run_time = current_time_;
            }

            // 8. 1초(tick) 동안 실행
            current_time_ += 1.0;
            current_job_.remain_time -= 1;
            
            // 9. 실행된 작업의 pass 값 증가
            pass_map[current_job_.name] += stride_map[current_job_.name];

            // 10. 작업 완료 처리
            if (current_job_.remain_time <= 0) {
                current_job_.completion_time = current_time_;
                end_jobs_.push_back(current_job_);
            }

            return current_job_.name;
        }
};
