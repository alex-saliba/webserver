#!/bin/bash
# Test CGI WebServ - Version complète

BASE_URL="http://localhost:8080"
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
PURPLE='\033[0;35m'
NC='\033[0m'

# Compteurs
TOTAL_TESTS=0
PASSED_TESTS=0
FAILED_TESTS=0

log() {
    echo -e "${BLUE}[$(date '+%H:%M:%S')]${NC} $1"
}

test_cgi() {
    local name="$1"
    local url="$2"
    local method="${3:-GET}"
    local data="$4"
    local expected_code="${5:-200}"
    
    ((TOTAL_TESTS++))
    log "🧪 Test: $name"
    
    local cmd="curl -s -w '%{http_code}' -o /tmp/cgi_response_$$ '$url'"
    if [ "$method" = "POST" ] && [ -n "$data" ]; then
        cmd="curl -s -w '%{http_code}' -X POST -d '$data' -o /tmp/cgi_response_$$ '$url'"
    fi
    
    local http_code=$(eval $cmd)
    
    if [ "$http_code" = "$expected_code" ]; then
        echo -e "   ${GREEN}✅ PASS${NC} (Code: $http_code)"
        ((PASSED_TESTS++))
        
        # Vérifier le contenu pour certains tests
        case "$name" in
            *"PHP"*) 
                if grep -q "PHP CGI fonctionne" /tmp/cgi_response_$$; then
                    echo -e "   ${GREEN}✅ Contenu PHP valide${NC}"
                else
                    echo -e "   ${YELLOW}⚠️  Contenu PHP suspect${NC}"
                fi
                ;;
            *"Python"*)
                if grep -q "Python CGI fonctionne" /tmp/cgi_response_$$; then
                    echo -e "   ${GREEN}✅ Contenu Python valide${NC}"
                else
                    echo -e "   ${YELLOW}⚠️  Contenu Python suspect${NC}"
                fi
                ;;
        esac
    else
        echo -e "   ${RED}❌ FAIL${NC} (Attendu: $expected_code, Reçu: $http_code)"
        ((FAILED_TESTS++))
        
        # Afficher les premières lignes de la réponse en cas d'erreur
        echo -e "   ${YELLOW}Début de la réponse:${NC}"
        head -5 /tmp/cgi_response_$$ | sed 's/^/     /'
    fi
    
    rm -f /tmp/cgi_response_$$
    echo
}

test_cgi_advanced() {
    local name="$1"
    local url="$2"
    local check_function="$3"
    
    ((TOTAL_TESTS++))
    log "🔬 Test avancé: $name"
    
    local response=$(curl -s "$url")
    local http_code=$(curl -s -w '%{http_code}' -o /dev/null "$url")
    
    if [ "$http_code" = "200" ]; then
        if $check_function "$response"; then
            echo -e "   ${GREEN}✅ PASS${NC} - Test avancé réussi"
            ((PASSED_TESTS++))
        else
            echo -e "   ${RED}❌ FAIL${NC} - Validation du contenu échouée"
            ((FAILED_TESTS++))
        fi
    else
        echo -e "   ${RED}❌ FAIL${NC} - Code HTTP: $http_code"
        ((FAILED_TESTS++))
    fi
    echo
}

check_json_response() {
    local response="$1"
    echo "$response" | python3 -m json.tool > /dev/null 2>&1
}

check_environment_vars() {
    local response="$1"
    echo "$response" | grep -q "REQUEST_METHOD" && 
    echo "$response" | grep -q "SCRIPT_NAME"
}

# Vérifier que le serveur est accessible
log "🔍 Vérification du serveur WebServ..."
if ! curl -s --connect-timeout 3 "$BASE_URL/" > /dev/null; then
    echo -e "${RED}❌ ERREUR: Serveur non accessible sur $BASE_URL${NC}"
    echo "   Vérifiez que WebServ est lancé avec: ./webserv test.conf"
    exit 1
fi
echo -e "${GREEN}✅ Serveur accessible${NC}"
echo

echo -e "${PURPLE}🚀 TESTS CGI WEBSERV - MODE COMPLET${NC}"
echo "========================================"

# Tests de base PHP
echo -e "\n${YELLOW}🐘 Tests PHP de base${NC}"
test_cgi "PHP Hello World" "$BASE_URL/cgi-bin/hello.php"
test_cgi "PHP avec query string" "$BASE_URL/cgi-bin/hello.php?name=test&value=123"
test_cgi "PHP POST simple" "$BASE_URL/cgi-bin/hello.php" "POST" "username=alice&password=secret"

# Tests de base Python
echo -e "\n${YELLOW}🐍 Tests Python de base${NC}"
test_cgi "Python Hello World" "$BASE_URL/cgi-bin/hello.py"
test_cgi "Python avec query string" "$BASE_URL/cgi-bin/hello.py?action=test&id=456"
test_cgi "Python POST simple" "$BASE_URL/cgi-bin/hello.py" "POST" "data=test&number=789"

# Tests avancés
echo -e "\n${YELLOW}🔬 Tests avancés${NC}"
test_cgi_advanced "PHP JSON Response" "$BASE_URL/cgi-bin/params.php" "check_json_response"
test_cgi_advanced "Python Debug Info" "$BASE_URL/cgi-bin/debug.py" "check_json_response"
test_cgi_advanced "Environment Variables" "$BASE_URL/cgi-bin/debug.py" "check_environment_vars"

# Tests de stress
echo -e "\n${YELLOW}🔥 Tests de stress${NC}"
test_cgi "Stress Test léger" "$BASE_URL/cgi-bin/stress.py?iterations=5"
test_cgi "Stress Test moyen" "$BASE_URL/cgi-bin/stress.py?iterations=10"

# Tests d'erreur
echo -e "\n${YELLOW}⚠️  Tests d'erreur${NC}"
test_cgi "Script inexistant" "$BASE_URL/cgi-bin/nonexistent.php" "GET" "" "404"
test_cgi "Extension non-CGI" "$BASE_URL/cgi-bin/test.txt" "GET" "" "404"

# Tests POST avancés
echo -e "\n${YELLOW}📤 Tests POST avancés${NC}"
test_cgi "POST JSON vers PHP" "$BASE_URL/cgi-bin/hello.php" "POST" '{"name":"test","value":123}'
test_cgi "POST multiline" "$BASE_URL/cgi-bin/hello.py" "POST" $'ligne1\nligne2\nligne3'

# Tests concurrents (si supporté)
echo -e "\n${YELLOW}🔄 Tests de concurrence${NC}"
log "Lancement de 5 requêtes simultanées..."
for i in {1..5}; do
    curl -s "$BASE_URL/cgi-bin/hello.php?concurrent=$i" > /tmp/concurrent_$i &
done
wait
echo -e "   ${GREEN}✅ Tests concurrents terminés${NC}"
rm -f /tmp/concurrent_*

# Résultats finaux
echo
echo -e "${PURPLE}📊 RÉSULTATS FINAUX${NC}"
echo "=================================="
echo -e "Tests total: ${BLUE}$TOTAL_TESTS${NC}"
echo -e "Tests réussis: ${GREEN}$PASSED_TESTS${NC}"
echo -e "Tests échoués: ${RED}$FAILED_TESTS${NC}"

if [ $FAILED_TESTS -eq 0 ]; then
    echo -e "\n${GREEN}🎉 TOUS LES TESTS CGI SONT PASSÉS !${NC}"
    echo -e "${GREEN}🏆 Votre implémentation CGI est robuste !${NC}"
    exit 0
else
    echo -e "\n${YELLOW}💡 Points d'amélioration détectés:${NC}"
    if [ $FAILED_TESTS -gt 3 ]; then
        echo "- Vérifiez la configuration CGI dans test.conf"
        echo "- Assurez-vous que les interpréteurs sont installés"
        echo "- Vérifiez les permissions des scripts (chmod +x)"
    fi
    echo "- Consultez les logs de WebServ pour plus de détails"
    exit 1
fi