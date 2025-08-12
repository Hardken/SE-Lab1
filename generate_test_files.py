import os
import random
import string

os.makedirs("test_data", exist_ok=True)

for i in range(1000):
    size = random.randint(1024, 5 * 1024 * 1024)  # entre 1 KB y 5 MB
    filename = f"test_data/file_{i+1}.txt"
    
    # 50% repetitivo, 50% aleatorio
    if random.random() < 0.5:
        content = ("ABCD1234" * (size // 8 + 1))[:size]
    else:
        content = ''.join(random.choices(string.ascii_letters + string.digits, k=size))
    
    with open(filename, "w", encoding="utf-8", errors="ignore") as f:
        f.write(content)

print("Generados 1000 archivos en ./test_data")