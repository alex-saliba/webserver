#!/usr/bin/env python3
import cgi
import os

print("Content-Type: text/html\n")

method = os.environ.get("REQUEST_METHOD", "GET")
form = cgi.FieldStorage()

print(f"<h1>{method} Request</h1>")
print("<pre>")
for key in form:
    print(f"{key} = {form.getvalue(key)}")
print("</pre>")

print('''
<form method="post">
    <input type="text" name="name" placeholder="Enter your name">
    <input type="submit" value="Submit via POST">
</form>
''')
