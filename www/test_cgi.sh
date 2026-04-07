#!/bin/bash
# test_cgi.sh

echo "🧪 Tests CGI Automatiques"
BASE_URL="http://localhost:8080/cgi-bin"

# Test 1: PHP
echo "Test 1: PHP CGI"
RESULT=$(curl -s $BASE_URL/hello.php)
if [[ $RESULT == *"Hello from PHP CGI"* ]]; then
    echo "✅ PHP CGI: PASS"
else
    echo "❌ PHP CGI: FAIL"
fi

# Test 2: Python
echo "Test 2: Python CGI"
RESULT=$(curl -s $BASE_URL/hello.py)
if [[ $RESULT == *"Hello from Python CGI"* ]]; then
    echo "✅ Python CGI: PASS"
else
    echo "❌ Python CGI: FAIL"
fi

# Test 3: Query String
echo "Test 3: Query String"
RESULT=$(curl -s "$BASE_URL/hello.php?test=123")
if [[ $RESULT == *"123"* ]]; then
    echo "✅ Query String: PASS"
else
    echo "❌ Query String: FAIL"
fi

# Test 4: POST
echo "Test 4: POST Data"
RESULT=$(curl -s -X POST -d "test=data" $BASE_URL/params.py)
if [[ $RESULT == *"POST"* ]]; then
    echo "✅ POST: PASS"
else
    echo "❌ POST: FAIL"
fi

# Test 5: Erreur 404
echo "Test 5: Erreur 404"
HTTP_CODE=$(curl -s -o /dev/null -w "%{http_code}" $BASE_URL/nonexistent.php)
if [[ $HTTP_CODE == "404" ]]; then
    echo "✅ 404 Error: PASS"
else
    echo "❌ 404 Error: FAIL (got $HTTP_CODE)"
fi

echo "🏁 Tests terminés!"