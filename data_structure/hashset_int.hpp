//github link: https://github.com/usausamikann/usausamikann-library
//hashset_int:整数型を保存する、やや高速なunordered_set
//verified with: https://atcoder.jp/contests/abc406/submissions/81335402
template<integral K>
struct hashset_int{
    static_assert(sizeof(K)<=8);
    private:
    //==乱数関連==
    static uint64_t splitmix64(uint64_t& state){
        state += 0x9e3779b97f4a7c15ULL;
        uint64_t x=state;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }
    static uint64_t get_pri(){
        static uint64_t rng_state = static_cast<uint64_t>( chrono::steady_clock::now().time_since_epoch().count() );
        return splitmix64(rng_state);
    }
    //==乱数関連ここまで==
    //==treap==
    //treap(1):nodeまわり
    int free_head=0; //空いているnodeの先頭index, dumpでよしなにして空いているnode間を連結する
    struct info{
        K key;
        int pos=-1; //active_ids内での位置
        uint64_t pri; //優先度
        array<int,2> cld;
    };
    vector<info> node;
    vector<int> active_ids; //activeなnodeのindexを格納, re-hashとイテレーターに用いる
    int get_new_node(const K& key){
        if(node.empty()) node.push_back(info{});
        int res=0;
        if(!free_head){
            node.push_back(info{});
            res=(int)node.size()-1;
        }
        else{
            res=free_head;
            free_head=node[free_head].pri; //priを流用して空nodeを連結する
        }
        node[res].key=key;
        node[res].pri=get_pri();
        //active_idsとの関係
        active_ids.push_back(res);
        node[res].pos=(int)active_ids.size()-1;
        return res;
    }
    void dump(int id){ //node[id]を初期化して空ノードとして処理
        //pri以外初期化
        node[id].key=K();
        node[id].cld=array<int,2>{};
        //pri流用
        node[id].pri=free_head;
        free_head=id;
        //active_idsとの関係
        int pos=node[id].pos;
        int last=active_ids.back();
        //active_idsとの関係(1): 末尾要素lastについて、node[last]を更新
        active_ids[pos]=last;
        node[last].pos=pos;
        //active_idsとの関係(2):active_idsの末尾削除
        active_ids.pop_back();
        node[id].pos=-1; //一応
    }
    //treap(2):各種基本機能(呼び出さない方)
    int rotate(int id, int dir){
        int p=id; int c=node[id].cld[dir];
        node[p].cld[dir]=node[c].cld[1-dir];
        node[c].cld[1-dir]=p;
        return c;
    }
    int private_insert(int rt, const K& key, bool& fg){ //rtを根とする部分木に要素keyを挿入して、新しくできた部分木の根を返す
        if(!rt){
            return get_new_node(key);
        }
        if(node[rt].key==key){
            fg=true;
            return rt;
        }
        int d=(node[rt].key<key);
        int cld_rt=private_insert(node[rt].cld[d],key,fg); //再帰的に挿入できる
        node[rt].cld[d]=cld_rt;
        if(node[rt].pri<node[cld_rt].pri){ //ヒープ条件を満たすようにする
            return rotate(rt,d);
        }
        else return rt;
    }
    int merge(int l, int r){ //(lを根とする部分木の全key)<(rを根とする部分木の全key)を条件に両者を併合
        if(!l) return r;
        if(!r) return l;
        if(node[l].pri>=node[r].pri){
            node[l].cld[1]=merge(node[l].cld[1],r);
            return l;
        }
        else{
            node[r].cld[0]=merge(l,node[r].cld[0]);
            return r;
        }
    }
    int private_erase(int rt, const K& key){ //rtを根とする部分木について、keyを削除した後の根を返す
        if(!rt) return 0;
        if(node[rt].key==key){
            int res= merge(node[rt].cld[0],node[rt].cld[1]);
            dump(rt);
            return res;
        }
        int d=(node[rt].key<key);
        node[rt].cld[d]=private_erase(node[rt].cld[d],key);
        return rt;
    }
    //treap(3):各種基本機能(呼び出す方)
    bool treap_exist(int rt, const K& key) const{
        int cur=rt;
        while(cur){
            if(node[cur].key==key) return true;
            int d=(node[cur].key<key);
            cur=node[cur].cld[d];
        }
        return false;
    }
    bool treap_insert(int& rt, const K& key){ //返り値はexistと同じ(既に木内に存在するとtrue)
        bool fg=false;
        rt=private_insert(rt,key,fg);
        return fg;
    }
    void treap_erase(int& rt, const K& key){
        rt=private_erase(rt,key);
    }
    void treap_clear(){
        node.clear();
        free_head=0;
        active_ids.clear();
    }
    //==treapここまで==
    //==hashset==
    vector<int> table;
    uint32_t bucket_of(const K& key) const {
        static const uint64_t salt = get_pri();
        uint64_t state=static_cast<uint64_t>(key)^salt;
        return splitmix64(state) & (table.size() - 1);
    }
    int insert_for_rehash(int rt, int id){ //treapについてrehash用の関数
        if(!rt) return id;
        int d=(node[rt].key<node[id].key);
        int cld_rt=insert_for_rehash(node[rt].cld[d],id);
        node[rt].cld[d]=cld_rt;
        if(node[rt].pri<node[cld_rt].pri) return rotate(rt,d);
        else return rt;
    }
    void rehash(uint32_t new_size){
        table.assign(new_size,0);
        for(int id : active_ids){
            node[id].cld={0,0}; //子のみ初期化
            int b=bucket_of(node[id].key);
            table[b]=insert_for_rehash(table[b],id);
        }
    }
    public:
    //insert(key): keyを挿入し、keyが新規要素ならtrueを返す
    bool insert(const K& key){
        if(table.empty()){
            rehash(8);
        }
        uint32_t b=bucket_of(key);
        bool res= (!treap_insert(table[b],key));
        if(active_ids.size()>table.size()){
            rehash(table.size()*2);
        }
        return res;
    }
    //erase(key): key削除
    void erase(const K& key){
        if(active_ids.empty()) return;
        uint32_t b=bucket_of(key);
        treap_erase(table[b],key);
    }
    //exist(key): keyが存在するか返す
    bool exist(const K& key) const{
        if(active_ids.empty()) return false;
        uint32_t b=bucket_of(key);
        return treap_exist(table[b],key);
    }
    //size(): サイズ取得
    uint32_t size() const{ return active_ids.size(); }
    //empty(): 空か返す
    bool empty() const{ return active_ids.empty(); }
    //clear(): 
    void clear(){
        table.clear();
        treap_clear();
    }
    //==イテレーター関連==
    struct iterator{
        const vector<info>* nodes;
        vector<int>::const_iterator it;
        //参照
        const K& operator*() const{
            return (*nodes)[*it].key;
        }
        const K* operator->() const{
            return &(*nodes)[*it].key;
        }
        //比較演算子
        bool operator==(const iterator& o) const{
            return nodes==o.nodes && it==o.it;
        }
        bool operator!=(const iterator& o) const{
            return !(*this==o);
        }
        //前置インクリメント・デクリメント
        iterator& operator++(){
            ++it;
            return *this;
        }
        iterator& operator--(){
            --it;
            return *this;
        }
        //後置インクリメント・デクリメント
        iterator operator++(int){
            iterator res=*this;
            ++(*this);
            return res;
        }
        iterator operator--(int){
            iterator res=*this;
            --(*this);
            return res;
        }
    };
    iterator begin() const{
        return {&node, active_ids.cbegin()};
    }
    iterator end() const{
        return {&node, active_ids.cend()};
    }
    //==イテレーター関連ここまで==
};
