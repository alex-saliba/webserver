# Résumé des concepts webserv - Projet 42

## 1. QU'EST-CE QU'UN SERVEUR WEB ?

**Définition simple :** Un programme qui écoute sur un port et répond aux demandes de pages web.

**Exemples célèbres :** Apache, Nginx

**Notre mission :** Recréer un mini-Apache/Nginx en C++

**Principe de base :**
- Écouter sur un port (ex: 8080)
- Recevoir des demandes HTTP ("donne-moi index.html")
- Chercher le fichier demandé
- Renvoyer le fichier ou une erreur (404)

---

## 2. LE PROTOCOLE HTTP

### Structure d'une requête HTTP :
```
GET /index.html HTTP/1.1    ← Ligne de requête (méthode, chemin, version)
Host: localhost:8080        ← Headers (infos supplémentaires)
Accept: text/html           
User-Agent: Mozilla/5.0...
                            ← Ligne vide (fin des headers)
[body optionnel]            ← Corps de la requête (pour POST)
```

### Structure d'une réponse HTTP :
```
HTTP/1.1 200 OK             ← Status line (version, code, message)
Content-Type: text/html     ← Headers de réponse
Content-Length: 52
Date: Mon, 23 Jun 2025...
                            ← Ligne vide
<html>Hello World!</html>   ← Corps de la réponse
```

### Méthodes HTTP principales :
- **GET** : "Donne-moi quelque chose" (fichiers, pages)
- **POST** : "Voici des données, traite-les" (formulaires, uploads)
- **DELETE** : "Supprime ça" (supprimer des fichiers)

### Codes de statut courants :
- **200 OK** : Tout va bien
- **404 Not Found** : Fichier introuvable
- **500 Internal Server Error** : Erreur serveur
- **301/302** : Redirection

---

## 3. CONCEPTS RÉSEAU ESSENTIELS

### Socket
**Analogie :** Une prise téléphonique pour internet

**Server socket :**
- Comme un standard téléphonique d'entreprise
- Écoute sur un port (ex: 8080)
- Attend que des clients se connectent

**Client socket :**
- Comme ton téléphone personnel
- Se connecte au serveur
- Échange des données (requêtes/réponses)

### epoll
**Problème :** Comment gérer 1000+ clients simultanément ?

**Solution :** epoll = surveillant qui observe des milliers de sockets

**Analogie :** Un réceptionniste d'hôtel qui surveille 50 téléphones en même temps

**Avantages :**
- Performance : 10 000+ connexions simultanées
- Efficacité : Seulement réveillé quand il y a du travail
- Scalabilité : Ajouter des clients ne ralentit pas

### Non-blocking I/O
**Principe :** Aucune fonction ne "bloque" jamais
- accept() retourne immédiatement même si personne ne se connecte
- recv() retourne immédiatement même s'il n'y a pas de données
**Résultat :** Le serveur reste toujours réactif

### Edge-triggered vs Level-triggered
**Level-triggered :** "Il y a des données à lire" (mode simple)
**Edge-triggered :** "De nouvelles données viennent d'arriver" (mode performance)

---

## 4. ARCHITECTURE DU PROJET WEBSERV

### Organisation générale :
```
main.cpp → Parse config → Lance Webserv → Boucle epoll infinie
```

### Phases du projet :
1. **Phase 1** (Fait) : Parser la config → Créer les structures de données
2. **Phase 2** (En cours) : Réseau + Parsing HTTP → Recevoir et comprendre
3. **Phase 3** (À faire) : Traitement → Implémenter GET/POST/DELETE + CGI
4. **Phase 4** (À faire) : Réponses → Générer et envoyer les réponses HTTP

### Classes principales :

**ConfigParser** : Transforme le fichier texte en objets C++
```nginx
server {                    → Objet Server
    listen 8080;           → _listen_ports.insert(8080)
    server_name localhost; → _server_names.push_back("localhost")
    location / {           → Objet Location avec _path = "/"
        methods GET POST;  → _methods = {"GET", "POST"}
        root /var/www;     → _root = "/var/www"
        index index.html;  → _index_files = {"index.html"}
    }
}
```

**Server** : Un serveur virtuel
- Ports d'écoute
- Noms de serveur 
- Pages d'erreur
- Locations/routes

**Location** : Les règles pour un chemin spécifique
- Méthodes autorisées (GET, POST...)
- Dossier racine
- Fichiers index
- Configuration CGI
- Uploads

**Webserv** : Le moteur réseau
- Gestion des sockets
- Configuration epoll
- Boucle d'événements

**Client** : Représente une connexion
- Buffer de lecture
- Parsing des requêtes HTTP
- État de la connexion

---

## 5. FLOW COMPLET D'UNE REQUÊTE

### Étapes détaillées :
```
1. Navigateur tape : http://localhost:8080/index.html
2. Connexion TCP → accept() crée un client_fd
3. epoll détecte : "Il y a des données à lire sur client_fd"
4. recv() lit : "GET /index.html HTTP/1.1\r\nHost: localhost..."
5. Parsing HTTP :
   - méthode = "GET"
   - path = "/index.html"  
   - headers = {"Host": "localhost:8080", ...}
6. Matching configuration :
   - Trouve le bon Server (port 8080)
   - Trouve la bonne Location (path="/")
7. Traitement de la requête :
   - Vérifier que GET est autorisé
   - Construire le chemin : /var/www + /index.html
   - Lire le fichier /var/www/index.html
8. Génération de la réponse :
   - "HTTP/1.1 200 OK\r\n"
   - "Content-Type: text/html\r\n"
   - "Content-Length: 1234\r\n\r\n"
   - [contenu du fichier]
9. send() renvoie la réponse au client
10. Client reçoit et affiche la page
```

---

## 6. CE QUI EST FAIT VS À FAIRE

### ✅ FAIT (par tes coéquipiers) :

**Parser de configuration :**
- Lit les fichiers .conf (comme nginx)
- Valide la syntaxe (ports, chemins, méthodes)
- Gère les tailles (10m, 1g)
- Messages d'erreur avec numéros de ligne

**Serveur réseau :**
- Création de sockets pour chaque port
- Configuration epoll (edge-triggered)
- Gestion des connexions multiples
- Mode non-bloquant

**Parsing HTTP :**
- Analyse des requêtes (méthode, path, headers)
- Support Content-Length et Transfer-Encoding chunked
- Validation des headers obligatoires
- Gestion des requêtes partielles

**Architecture :**
- Classes bien organisées et séparées
- Gestion d'erreurs robuste
- Code extensible

### ❌ À FAIRE :

**Méthodes HTTP :**
- GET : Servir des fichiers statiques
- POST : Gérer les uploads, formulaires
- DELETE : Supprimer des fichiers

**Génération de réponses :**
- Construire les réponses HTTP correctes
- Headers appropriés (Content-Type, Date...)
- Gestion des codes d'erreur

**CGI :**
- Exécuter des scripts PHP/Python
- Variables d'environnement
- Communication avec les processus

**Fonctionnalités avancées :**
- Pages d'erreur personnalisées
- Autoindex (listing de dossiers)
- Redirections
- Timeouts

---

## 7. POINTS TECHNIQUES IMPORTANTS

### Edge-triggered epoll :
- Plus performant que level-triggered
- DOIT lire TOUTES les données disponibles à chaque événement
- D'où les boucles while(true) dans accept() et recv()

### Gestion d'état :
- Chaque client a son propre buffer
- Les requêtes peuvent arriver par morceaux
- isHttpRequestComplete() vérifie si on a tout reçu

### Validation robuste :
- Ports entre 1-65535
- Chemins qui commencent par '/'
- Headers HTTP valides
- Gestion des clients malveillants

### Matching intelligent :
- Pour /images/cat.jpg :
  * Location "/" → match mais pas précis
  * Location "/images/" → match et plus précis
  * Utilise "/images/"

### Performance :
- Un seul thread gère des milliers de clients
- Aucune allocation dynamique dans la boucle principale
- Buffers réutilisés

---

## 8. OÙ TU PEUX CONTRIBUER

### Recommandations pour débuter :

**1. GET method (plus facile) :**
- Lire un fichier sur le disque
- Déterminer le Content-Type
- Construire la réponse HTTP
- Gérer les erreurs (404, 403)

**2. Génération de réponses :**
- Classe Response avec méthodes utilitaires
- Headers standards (Date, Server, Content-Length)
- Codes d'erreur avec pages personnalisées

**3. Tests et debugging :**
- Créer des fichiers de config simples
- Tester avec curl et navigateurs
- Vérifier les logs d'erreur

### Fichiers à regarder en priorité :
- `methods/get.cpp` (vide, à implémenter)
- `response.cpp` (vide, à implémenter)  
- `client.cpp` (parsing fait, génération réponse à ajouter)

### Outils de test utiles :
```bash
# Tester une requête simple
curl -v http://localhost:8080/

# Voir les headers
curl -I http://localhost:8080/index.html

# Test POST
curl -X POST -d "data=test" http://localhost:8080/upload

# Stress test
ab -n 1000 -c 10 http://localhost:8080/
```

---

## 9. RESSOURCES ET RÉFÉRENCES

### Standards HTTP :
- RFC 7230-7235 (HTTP/1.1)
- MDN Web Docs (HTTP headers, status codes)

### Documentation système :
- man epoll (Linux)
- man socket (sockets)
- man fcntl (non-blocking)

### Serveurs de référence :
- Configuration nginx
- Documentation Apache

### Debugging :
- gdb pour le débogage
- valgrind pour les fuites mémoire
- strace pour les appels système

---

## CONCLUSION

Tu maîtrises maintenant :
- Les concepts fondamentaux des serveurs web
- L'architecture du projet webserv
- Le protocole HTTP
- Les concepts réseau (sockets, epoll)
- L'organisation du code existant

Tu es prêt à contribuer sur l'implémentation des méthodes HTTP et la génération des réponses !

Le plus dur (configuration + réseau + parsing) est fait.
Il reste la partie "métier" (servir des fichiers, gérer les uploads).

Bon courage ! 💪


Est-ce que je devrai augmenter mon temp_buffer de 1Kb a 16 Kb comme Nginx ? ca lira plus vite ?

si je ne met pas de client_max_body_size, y a t il une valeur par defaut ?

j ai rajoute size_t expected_content_length; dans client.hpp. ou mettre a jour la valeur ?

je vais t envoyer fichier par fichier si tu es d accord pour m aider a repasser dans tous ce qu on a fait, tout cleaner et bien structurer. pourrais tu aussi me dire quels messages DEBUG devrai je laisser et lesquels je peux supprimer. 

je vais enlever les commentaires et mettre des commentaires en anglais au dessus des fonctions qui resument la fonction. je voudrais aussi un plan etape par etape pour comprendre le fonctionnement de chaque fichiers GET POST DELETE CGI