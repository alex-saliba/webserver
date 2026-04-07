#!/usr/bin/python3
import os
import sys
import json

print("Content-Type: application/json\n")

debug_info = {
    "cgi_version": "1.1",
    "python_version": sys.version,
    "environment_variables": {},
    "post_data": None,
    "working_directory": os.getcwd(),
    "script_path": __file__ if '__file__' in globals() else "Unknown"
}

# Variables d'environnement CGI importantes
cgi_vars = [
    'REQUEST_METHOD', 'QUERY_STRING', 'CONTENT_TYPE', 'CONTENT_LENGTH',
    'SCRIPT_NAME', 'SCRIPT_FILENAME', 'REQUEST_URI', 'SERVER_NAME',
    'SERVER_PORT', 'SERVER_PROTOCOL', 'GATEWAY_INTERFACE', 'REMOTE_ADDR'
]

for var in cgi_vars:
    debug_info["environment_variables"][var] = os.environ.get(var, "NOT_SET")

# Lire POST data si disponible
if os.environ.get('REQUEST_METHOD') == 'POST':
    content_length = int(os.environ.get('CONTENT_LENGTH', 0))
    if content_length > 0:
        debug_info["post_data"] = sys.stdin.read(content_length)

print(json.dumps(debug_info, indent=2))
