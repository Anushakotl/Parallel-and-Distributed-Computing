#include <iostream>
#include <vector>
#include <cmath>
#include <thread>
#include <algorithm>

using namespace std;

// Using a global vector for the bits to make it easy for threads to access
// 0 means Prime, 1 means Composite
vector<uint64_t> bits;

// Helper to set a bit to 1 (mark as composite)
void set_bit(uint64_t idx) {
    uint64_t word_index = idx / 64;
    uint64_t bit_index = idx % 64;
    bits[word_index] |= (1ULL << bit_index);
}

// Check if a bit is 0 (is prime)
bool is_prime_bit(uint64_t idx) {
    uint64_t word_index = idx / 64;
    uint64_t bit_index = idx % 64;
    return !(bits[word_index] & (1ULL << bit_index));
}

// The function that each thread will run
void worker(uint64_t start_word, uint64_t end_word, const vector<uint64_t>& seed_primes) {
    uint64_t min_bit_idx = start_word * 64;
    uint64_t max_bit_idx = end_word * 64;

    for (uint64_t p : seed_primes) {
        uint64_t start_idx = (p * p) / 2;

        // If the starting point is before our chunk, jump forward
        if (start_idx < min_bit_idx) {
            // Find how many steps of 'p' we need to skip
            uint64_t diff = min_bit_idx - start_idx;
            uint64_t skips = (diff + p - 1) / p; 
            start_idx += skips * p;
        }

        // Mark multiples of p in this thread's range
        for (uint64_t i = start_idx; i < max_bit_idx; i += p) {
            // We can write directly because threads own distinct words
            set_bit(i);
        }
    }
}

uint64_t parallel_eratosthenes(uint64_t n) {
    // 1. Initialization
    uint64_t num_bits = (n + 1) / 2;
    uint64_t num_words = (num_bits + 63) / 64;
    
    bits.assign(num_words, 0); // Initialize all to 0 (Prime)

    // 0 and 1 are not prime
    set_bit(0); 

    // 2. Sequential Step: Find primes up to sqrt(n)
    uint64_t limit = sqrt(n);
    vector<uint64_t> seed_primes;

    // Standard sieve for the small part
    uint64_t limit_idx = (limit + 1) / 2;
    
    for (uint64_t i = 1; i < limit_idx; i++) { // start from 3 (index 1)
        if (is_prime_bit(i)) {
            uint64_t p = 2 * i + 1;
            seed_primes.push_back(p);
            
            // Mark multiples for the sequential part
            for (uint64_t j = i + p; j < limit_idx; j += p) {
                set_bit(j);
            }
        }
    }

    // 3. Parallel Step: Split the rest of the array among threads
    int num_threads = 4; 
    vector<thread> threads;
    
   
    uint64_t words_per_thread = num_words / num_threads;
    
    for (int t = 0; t < num_threads; t++) {
        uint64_t start = t * words_per_thread;
        uint64_t end = (t == num_threads - 1) ? num_words : start + words_per_thread;
        
        
        threads.push_back(thread(worker, start, end, ref(seed_primes)));
    }

    // Wait for threads
    for (auto& th : threads) {
        th.join();
    }

    // 4. Count primes
    uint64_t count = 1; 
    for (uint64_t i = 1; i < num_bits; i++) {
        if (is_prime_bit(i)) {
            count++;
        }
    }
    
    return count;
}

int main() {
    uint64_t n = 100000000; // 100 Million
    
    cout << "Calculating primes up to " << n << "..." << endl;
    
    uint64_t result = parallel_eratosthenes(n);
    
    cout << "Found " << result << " primes." << endl;
    
    return 0;
}