#!/usr/bin/python3
import os
import time

print("Content-Type: text/html")
print()

start_time = time.time()

print("<h1>⚡ Stress Test</h1>")
print(f"<p>PID: {os.getpid()}</p>")
print(f"<p>Start time: {start_time}</p>")

# Simuler du travail
total = 0
for i in range(100000):
    total += i

end_time = time.time()
print(f"<p>Calculation: {total}</p>")
print(f"<p>Duration: {end_time - start_time:.3f} seconds</p>")
print(f"<p>Memory usage: Light calculation completed</p>")
