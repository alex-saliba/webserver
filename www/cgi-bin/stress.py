
#!/usr/bin/python3
import os
import sys
import time
import random

print("Content-Type: text/plain\n")

# Paramètres de stress
iterations = int(os.environ.get('QUERY_STRING', '10').split('=')[-1]) if 'iterations' in os.environ.get('QUERY_STRING', '') else 10
delay = 0.1

print(f"🔥 STRESS TEST - {iterations} iterations")
print(f"Process PID: {os.getpid()}")
print(f"Working directory: {os.getcwd()}")
print("-" * 50)

for i in range(iterations):
    # Simulation de travail
    result = sum(random.randint(1, 1000) for _ in range(1000))
    print(f"Iteration {i+1}/{iterations}: {result}")
    time.sleep(delay)
    sys.stdout.flush()

print("-" * 50)
print("✅ STRESS TEST TERMINÉ")