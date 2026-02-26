import threading
import random
import queue
import time
from enum import Enum
from colorama import init, Fore, Style


# Iterative Function to calculate
# (a^n)%p in O(logy)
def power(a, n, p):
    res = 1
    # Update 'a' if 'a' >= p
    a = a % p

    while n > 0:
        # If n is odd, multiply
        # 'a' with result
        if n % 2:
            res = (res * a) % p
            n = n - 1
        else:
            a = (a ** 2) % p

            # n must be even now
            n = n // 2

    return res % p

def miller_rabin(n, k=5):  # k to liczba powtórzeń
    if n <= 1 or n == 4:
        return False
    if n <= 3:
        return True

    # Znajdź d tak, że n = 2^r * d + 1 dla nieparzystego d
    r, d = 0, n - 1
    while d % 2 == 0:
        d //= 2
        r += 1

    # Testuj k razy
    for _ in range(k):
        a = random.randint(2, n - 2)
        x = power(a, d, n)

        if x == 1 or x == n - 1:
            continue

        for _ in range(r - 1):
            x = power(x, 2, n)
            if x == n - 1:
                break
        else:
            return False

    return True

def SearchMillerRabin(maxFound):
    k=3
    number = maxFound + 1
    while not miller_rabin(number, k):
        number += 1
    return number

# If n is prime, then always returns true,
# If n is composite than returns false with
# high probability Higher value of k increases
# probability of correct result

def isPrimeFermat(n, k):
    # Corner cases
    if n == 1 or n == 4:
        return False
    elif n == 2 or n == 3:
        return True

    # Try k times
    else:
        for i in range(k):

            # Pick a random number
            # in [2..n-2]
            # Above corner cases make
            # sure that n > 4
            a = random.randint(2, n - 2)

            # Fermat's little theorem
            if power(a, n - 1, n) != 1:
                return False

    return True

def SearchNextFermat(maxFound):
    k=3
    number = maxFound + 1
    while not isPrimeFermat(number, k):
        number += 1

    # print(number)
    # q.put(number)
    return number

def sito(maxFound, onlyCheck):
    if onlyCheck:
        n = maxFound
    else:
        n = maxFound ** 2 + 1

    L = [0] + n * [1]
    p = 2
    q = p * p
    while q <= n:
        if L[p] == 1:
            i = q
            while i <= n:
                L[i] = 0
                i = i + p
        p = p + 1
        q = p * p
    M = []
    for i in range(1, n+1):
        if L[i] == 1:
            M.append(i)
    for number in M:
        if onlyCheck:
            if number==maxFound:
                # print(number)
                # queue.put(number)
                return True
        else:
            if number>maxFound:
                # print(number)
                # queue.put(number)
                return number
    # print(M)
    return 0

def worker(name, type, candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock):
    number = latest_prime["value"]
    while True:
        with lock:
            max_known = latest_prime["value"]
        number = max(number, max_known)

        tStart = time.time()
        if type == 1:
            new_prime = SearchNextFermat(number)
        elif type == 2:
            new_prime = sito(number, False)
        elif type == 3:
            new_prime = SearchMillerRabin(number)

        with lock:
            if new_prime > latest_prime["value"]:
                tEnd = time.time()
                dTime = tEnd - tStart
                print(f"{name} found new candidate: {new_prime} in {dTime:.5f} seconds")
                candidate_queue.put(new_prime)

        #checking if there is voting
        try:
            candidate = vote_request_queue.get(timeout=0.5)
            if type == 1:
                isPrime = isPrimeFermat(candidate, 3)
            elif type == 2:
                isPrime = sito(candidate, True)
            elif type == 3:
                isPrime = miller_rabin(candidate, 3)

            print(f"{name} voted {'YES' if isPrime else 'NO'} on {candidate}\n")
            vote_response_queue.put((name, candidate, isPrime))
        except queue.Empty:
            pass

        time.sleep(0.1)


def leader(candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock):
    with open('primes.txt', 'w') as file:
        file.write("")
    while True:
        candidate = candidate_queue.get()
        with lock:
            if candidate <= latest_prime["value"] :
                continue  #too small number
        print(Fore.YELLOW + f"\n[LEADER] New candidate received: {candidate} – starting vote\n" + Style.RESET_ALL)

        for _ in range(NUM_WORKERS):
            vote_request_queue.put(candidate)

        votes = []
        while len(votes) < NUM_WORKERS:
            try:
                name, c, n = vote_response_queue.get(timeout=3)
                if c == candidate:
                    votes.append(n)
            except queue.Empty:
                print("[LEADER] Timeout while waiting for votes")
                break

        yes_votes = votes.count(True)
        if yes_votes > NUM_WORKERS // 2:
            with lock:
                latest_prime["value"] = candidate
            print(Fore.GREEN + f"[LEADER] ✅ {candidate} accepted as PRIME ({yes_votes}/{NUM_WORKERS})\n"+ Style.RESET_ALL)

            with open('primes.txt', 'a') as file:
                file.write(f"{candidate}\n")

    else:
            print(Fore.RED +f"[LEADER] ❌ {candidate} rejected ({yes_votes}/{NUM_WORKERS})\n" + Style.RESET_ALL)


if __name__ =="__main__":
    init()
    candidate_queue = queue.Queue()  # worker -> leader
    vote_request_queue = queue.Queue()  # leader -> workers
    vote_response_queue = queue.Queue()  # workers -> leader
    NUM_WORKERS = 3
    lock = threading.Lock()
    latest_prime = {"value": 1}


    t_leader = threading.Thread(target=leader, args=(candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock))
    t_worker1 = threading.Thread(target=worker, args=(f"FERMAT Worker", 1, candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock))
    t_worker2 = threading.Thread(target=worker, args=(f"SITO Worker", 2,candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock))
    t_worker3 = threading.Thread(target=worker, args=(f"Miller-Rabin Worker", 3, candidate_queue, vote_request_queue, vote_response_queue, latest_prime, lock))

    t_leader.start()
    t_worker1.start()
    t_worker2.start()
    t_worker3.start()

    t_leader.join()
    t_worker1.join()
    t_worker2.join()
    t_worker3.join()



