import asyncio
import hashlib
import random
import sys
import time
from itertools import product
import asyncio
from PIL import Image


async def negativePhoto(partOfImg):
    negative_image = Image.eval(partOfImg, lambda x: 255 - x)
    return negative_image


async def main():
    img = Image.open(r"obraz.jpg")
    img.show()
    if len(sys.argv) <= 1:
        numOfThreads = 2
    else:
        argument = int(sys.argv[1])
        numOfThreads = argument
    print(numOfThreads)
    listOfCroppedImages = []
    width, height = img.size
    deltaDistance = width // numOfThreads
    for i in range(numOfThreads):
        left = i * deltaDistance
        right = left + deltaDistance
        im1 = img.crop((left, 0, right, height))
        listOfCroppedImages.append(im1)

    # for im in listOfCroppedImages:
    #     im.show()

    tasks = []
    start = time.time()
    for i in range(numOfThreads):
        task = asyncio.create_task(negativePhoto(listOfCroppedImages[i]))
        tasks.append(task)


    results = await asyncio.gather(*tasks)
    # for result in results:
    #     result.show()

    negImg = Image.new('RGB', (width, height))
    for index, im in enumerate(results):
        if im is not None:
            left = index * deltaDistance
            negImg.paste(im, (left, 0))

    negImg.show()
    end = time.time()
    dTime = end - start
    print("Time: {}s".format(dTime))


asyncio.run(main())