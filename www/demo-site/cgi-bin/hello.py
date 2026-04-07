#!/usr/bin/python3
import os
import sys
from datetime import datetime

print("Content-Type: text/html\n")

print("<!DOCTYPE html>")
print("<html><head><title>Python CGI Test</title></head>")
print("<body>")
print("<h1>🐍 Python CGI fonctionne !</h1>")

print(f"<p>Méthode: {os.environ.get('REQUEST_METHOD', 'Inconnue')}</p>")
print(f"<p>Script: {os.environ.get('SCRIPT_NAME', 'Inconnu')}</p>")
print(f"<p>Query: {os.environ.get('QUERY_STRING', 'Aucune')}</p>")
print(f"<p>Host: {os.environ.get('SERVER_NAME', 'Inconnu')}</p>")
print(f"<p>Timestamp: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}</p>")

if os.environ.get('REQUEST_METHOD') == 'POST':
    content_length = int(os.environ.get('CONTENT_LENGTH', 0))
    if content_length > 0:
        post_data = sys.stdin.read(content_length)
        print("<h2>Données POST:</h2>")
        print(f"<pre>{post_data}</pre>")

print("</body></html>")