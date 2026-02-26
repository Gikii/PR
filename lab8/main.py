import asyncio
import hashlib
import random
import sys
import time
from itertools import product
import asyncio

characters = ["a", "b" , "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "A", "B", "C", "D", "E", "F",
              "G", "H", "I", "J", "K", "L", "M", "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "!", "@", "#", "$", "%", "^", "&", "*", "(", ")"]


found_event = asyncio.Event()

def generateCombinations(characters, size):
    combinations = product(characters, repeat=size)
    return list(combinations)

def hash_password(password):
    sha256_hash = hashlib.sha256()
    sha256_hash.update(password.encode('utf-8'))
    return sha256_hash.hexdigest()

async def crack_pass(array, answer):
    if found_event.is_set():
        return
    for i in range(len(array)):
        password = ''.join(array[i])
        hashed_password = hash_password(password)
        if hashed_password == answer:
            print(password)
            found_event.set()
            return password



async def main():
    # length = 4
    # toCrack_password = "d17bf024d6ee0527ced15648cedf2e5c710a2fc2b24aec5c7549159a14c7732d"
    toCrack_password = sys.argv[1]
    length = int(sys.argv[2])
    combinations = generateCombinations(characters, length)
    N = len(combinations)
    print(N)

    tasks = []
    numOfTasks = 8

    start = time.time()
    for i in range(numOfTasks):
        sN = int(i / numOfTasks * N)
        eN = int((i+1) / numOfTasks * N)
        fractionOfArray = combinations[sN:eN]

        task = asyncio.create_task(crack_pass(fractionOfArray, toCrack_password))
        tasks.append(task)


    await asyncio.gather(*tasks)
    end = time.time()
    dTime = end - start
    print("Time: {}s".format(dTime))


asyncio.run(main())

