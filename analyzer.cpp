#include <bits/stdc++.h>
using namespace std;

// ---------- Trie for weak keywords ----------
struct TrieNode {
    bool end = false;
    unordered_map<char, TrieNode*> nxt;
};
void insertTrie(TrieNode* root, const string &s) {
    TrieNode* cur = root;
    for(char c: s){
        char x = tolower(static_cast<unsigned char>(c));
        if(!cur->nxt[x]) cur->nxt[x] = new TrieNode();
        cur = cur->nxt[x];
    }
    cur->end = true;
}
bool containsTrieSubstring(TrieNode* root, const string &s) {
    int n = (int)s.size();
    for(int i=0;i<n;i++){
        TrieNode* cur = root;
        int j = i;
        while(j<n){
            char x = tolower(static_cast<unsigned char>(s[j]));
            if(!cur->nxt.count(x)) break;
            cur = cur->nxt[x];
            if(cur->end) return true;
            j++;
        }
    }
    return false;
}

// ---------- KMP helper to find repeated substring pattern ----------
vector<int> kmp_lps(const string &pat){
    int n = (int)pat.size();
    vector<int> lps(n,0);
    for(int i=1,len=0;i<n;){
        if(pat[i]==pat[len]) lps[i++] = ++len;
        else if(len) len = lps[len-1];
        else lps[i++] = 0;
    }
    return lps;
}
bool has_repeated_block(const string &s){
    int n = (int)s.size();
    if(n < 2) return false;
    vector<int> lps = kmp_lps(s);
    int l = lps.back();
    // If the string is made of repeating a block at least twice
    return (l > 0 && n % (n - l) == 0 && (n / (n - l) >= 2));
}

bool has_long_sequence(const string &s){
    int n = (int)s.size();
    for(int i=0;i<n;i++){
        int cntInc = 1, cntDec = 1;
        for(int j=i+1;j<n;j++){
            if(s[j] - s[j-1] == 1) cntInc++;
            else break;
        }
        for(int j=i+1;j<n;j++){
            if(s[j-1] - s[j] == 1) cntDec++;
            else break;
        }
        if(cntInc>=3 || cntDec>=3) return true;
    }
    return false;
}

string json_escape(const string &s){
    string out;
    out.reserve(s.size());
    for(char c: s){
        if(c=='"') out += "\\\"";
        else if(c=='\\') out += "\\\\";
        else out += c;
    }
    return out;
}

int main(int argc, char** argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string password;
    if(argc>=2){
        // Support argv passwords with spaces
        password = argv[1];
        for(int i=2;i<argc;i++){ password += " "; password += argv[i]; }
    } else {
        if(!getline(cin,password)) return 0;
    }

    vector<string> weak = {
        "password","1234","12345","123456","qwerty","admin","letmein",
        "abcd","1111","0000","pass","welcome","iloveyou","dragon","sunshine"
    };
    auto* root = new TrieNode();
    for(auto &w: weak) insertTrie(root,w);

    int score = 0;
    vector<string> reasons;
    set<string> suggestionsSet;

    int n = (int)password.size();
    if(n==0){
        cout << "{\"score\":0,\"category\":\"Weak\",\"reasons\":[\"empty password\"],\"suggestions\":[\"Enter a password\",\"Use at least 8 characters\"]}";
        return 0;
    }

    // Length rules
    if(n < 8){
        reasons.push_back("Too short: use at least 8 characters");
        suggestionsSet.insert("Increase length to at least 8 characters");
    }
    else if(n > 20){
        reasons.push_back("Too long: maximum allowed length is 20 characters");
        suggestionsSet.insert("Reduce length to 20 characters or fewer");
    }
    else {
        score += (n >= 12 ? 4 : 3);
    }

    // Character variety
    bool hasLower=false, hasUpper=false, hasDigit=false, hasSymbol=false;
    for(char c: password){
        unsigned char uc = static_cast<unsigned char>(c);
        if(islower(uc)) hasLower=true;
        else if(isupper(uc)) hasUpper=true;
        else if(isdigit(uc)) hasDigit=true;
        else hasSymbol=true;
    }
    if(hasLower) score += 1; else suggestionsSet.insert("Include at least one lowercase letter");
    if(hasUpper) score += 1; else suggestionsSet.insert("Include at least one uppercase letter");
    if(hasDigit) score += 1; else suggestionsSet.insert("Include digits (0-9)");
    if(hasSymbol) score += 1; else suggestionsSet.insert("Include symbols like !@#$%^&*");

    bool containsWeak = containsTrieSubstring(root,password);
    if(containsWeak){
        score -= 3;
        reasons.push_back("Contains common weak words/numbers");
        suggestionsSet.insert("Avoid common words like 'password', '1234', 'qwerty'");
    }

    if(has_repeated_block(password)){
        score -= 2;
        reasons.push_back("Contains repeated patterns (e.g., 'abcabc' or '1111')");
    }

    if(has_long_sequence(password)){
        score -= 1;
        reasons.push_back("Contains sequential characters (like '1234' or 'abcd')");
    }

    // Score clamp
    score = max(0, min(10, score));

    // Category
    string category;
    if(n < 8 || n > 20) category = "Weak";
    else if(score <= 3) category = "Weak";
    else if(score <= 7) category = "Moderate";
    else category = "Strong";

    // General suggestions only when relevant
    if(n < 8) suggestionsSet.insert("Use at least 8 characters for better security");
    suggestionsSet.insert("Use a passphrase (multiple unrelated words) for high entropy");

    // Serialize suggestions (deduped)
    vector<string> suggestions(suggestionsSet.begin(), suggestionsSet.end());

    cout << "{";
    cout << "\"score\":" << score << ",";
    cout << "\"category\":\"" << category << "\",";
    cout << "\"reasons\":[";
    for(size_t i=0;i<reasons.size();++i){
        cout << "\"" << json_escape(reasons[i]) << "\"";
        if(i+1<reasons.size()) cout << ",";
    }
    cout << "],";
    cout << "\"suggestions\":[";
    for(size_t i=0;i<suggestions.size();++i){
        cout << "\"" << json_escape(suggestions[i]) << "\"";
        if(i+1<suggestions.size()) cout << ",";
    }
    cout << "]";
    cout << "}";
    return 0;
}