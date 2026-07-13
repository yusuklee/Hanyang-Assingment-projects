#include "bpt.h"

static FILE *fp = NULL; //데이터파일
static uint64_t root_pn=0; //루트 페이지 번호


static void read_page(uint64_t pn, Page *p){ //pn에 해당하는 페이지를 p에 넣어준다
    fseek(fp, pn * PAGE_SIZE, SEEK_SET); // fp 를 찾고자 하는 페이지시작으로 이동
    fread(p->raw, PAGE_SIZE, 1, fp); // 저장할위치, 덩어리 크기, 덩어리 개수, 시작점
} // 이함수는 그래서 해당 페이지 번호로 이동하여 1페이지 크기만큼을 p에 저장한다

static void write_page(uint64_t pn ,Page *p){
    fseek(fp, pn * PAGE_SIZE, SEEK_SET);
    fwrite(p->raw, PAGE_SIZE, 1,fp);
    fflush(fp);
}

//새로운 페이지를 주기 (freePage list 에서 꺼내거나 그게없다면 파일끝에 추가하기) 참고로 free page는 기존에 존재하다가 삭제된애들이 들어가는곳
static uint64_t alloc_page(void){ // 그래서 처음에는 free page가 존재하지않는다.
    Page h;
    read_page(0, &h); //헤더 페이지 읽고
    uint64_t pn; //페이지 번호띠
    if(h.header.free_pagenum!=0){ //free page가 잇다면 
        pn = h.header.free_pagenum;
        Page f;
        read_page(pn, &f); //free page를 f에 저장
        h.header.free_pagenum = f.free_pg.next_free; //지금 free page 제일 앞에잇는거 가져와서 쓰려하니까 2번째 걸로 헤더를 설정해야겟제
    }else{
        pn = h.header.num_pages; //free page가 없어서 페이지를 하나 추가하는것
        h.header.num_pages++;
    }
    write_page(0, &h); //헤더 저장하고
    Page blank; 
    memset(&blank, 0, PAGE_SIZE); //blank라는 페이지를 0으로 pagesize만큼 채움 0하나당 1바이트
    write_page(pn, &blank); //free page를 0으로 채우고
    return pn; //페이지 번호받기
} 

static void free_page(uint64_t pn){
    Page h, f;
    read_page(0, &h); //헤더 
    memset(&f, 0 ,PAGE_SIZE);
    f.free_pg.next_free = h.header.free_pagenum;
    write_page(pn,&f);
    h.header.free_pagenum=pn;
    write_page(0,&h);
}

//루트 페이지 번호 바꾸기
static void set_root(uint64_t pn){
    root_pn = pn;
    Page h;
    read_page(0, &h);
    h.header.root_pagenum = pn;
    write_page(0, &h);
}

int open_table(char *pathname){
    if(fp) fclose(fp); //read_page안에서 fp를사용하기때문에 fp를 읽고자하는 파일로 가리키기만하고나서 read_page를하면 됨ㅇㅇ
    fp = fopen(pathname, "rb+"); //읽기쓰기모드
    if (!fp){
        fp = fopen(pathname, "wb+"); //새로만드는거인듯 
        Page h;
        memset(&h,0,PAGE_SIZE);
        h.header.num_pages=1;
        write_page(0,&h);
        root_pn=0;
                 //파일이 없으면 파일만들고 거기서 헤더 페이지만 만듬, 리프나 내부 페이지는없음
    }else{ //파일이 존재하면 h는 헤더 페이지 가리키고 root_pn도 설정하고 음.. 그건위도같지만 fp는 그파일을 가리키고
        Page h;
        read_page(0, &h);
        root_pn = h.header.root_pagenum;
    }
    return 0;
}

// 검색
static uint64_t find_leaf(int64_t key){ //key 8바이트 실제 데이터 120바이트 엿던거같은디
    if (root_pn==0)return 0; //아무것도안만들어져잇는거 그래서 루트가 리프가댐
    uint64_t cur = root_pn;
    Page p;
    read_page(cur, &p);

    while (!p.internal.hdr.is_leaf)
    {
        int i=0;
        int n = p.internal.hdr.num_keys;
        while (i<n && key >=p.internal.entries[i].key) i++;
        if(i==0)cur=p.internal.hdr.special;
        else cur = p.internal.entries[i-1].child; //자식의 페이지번호가 적혀잇음
        read_page(cur, &p);
    }
    return cur; //key가 들어가야될 리프 페이지의 번호를돌려줌
}

char * db_find(int64_t key){
    uint64_t lpn = find_leaf(key); //lpn = 리프 페이지 번호
    if (lpn==0)return NULL;
    Page p;
    read_page(lpn, &p); //리프페이지 읽어서 p에박기
    for(int i=0;i<(int)p.leaf.hdr.num_keys; i++){
        if(p.leaf.records[i].key==key){
            char *ret = (char *)malloc(VALUE_SIZE);
            memcpy(ret, p.leaf.records[i].value, VALUE_SIZE);
            return ret;
        }
    }
    return NULL;
}//리프페이지에 key가 존재하면 그놈과 연결된 value를 가리키는 포인터를 반환 

//삽입
static void insert_into_parent(uint64_t left, int64_t key, uint64_t right); //일단 선언해둬서 사용 

//빈트리에 첫삽입
static void start_new_tree(int64_t key, char *value){
    uint64_t pn = alloc_page();
    Page p;
    memset(&p, 0, PAGE_SIZE);
    p.leaf.hdr.is_leaf=1;
    p.leaf.hdr.num_keys=1;
    p.leaf.records[0].key=key;
    strncpy(p.leaf.records[0].value, value, VALUE_SIZE-1);
    write_page(pn, &p);
    set_root(pn);
}

//리프에 여유잇을떄 삽입
static void insert_into_leaf(uint64_t lpn, int64_t key, char * value){
    Page p;
    read_page(lpn, &p);
    int n = p.leaf.hdr.num_keys;

    //삽입 위치 찾기
    int pos =0;
    while (pos<n && p.leaf.records[pos].key <key)pos++;
    
    for(int i=n; i>pos;i--)p.leaf.records[i] = p.leaf.records[i-1];
    p.leaf.records[pos].key = key; 
    memset(p.leaf.records[pos].value, 0, VALUE_SIZE);
    strncpy(p.leaf.records[pos].value, value, VALUE_SIZE-1);
    p.leaf.hdr.num_keys++;
    write_page(lpn, &p);
    
}

//리프 꽉찻을때
static void insert_leaf_split(uint64_t lpn, int64_t key, char *value){
    Page old;
    read_page(lpn, &old);
    int n = old.leaf.hdr.num_keys; //31이겟지

    Record temp[LEAF_ORDER]; //기존 31개 + 새로들어온거 1개
    int pos =0;
    while(pos<n && old.leaf.records[pos].key <key)pos++;
    int j=0;
    for(int i=0;i<n;i++){
        if(j==pos)j++;
        temp[j] = old.leaf.records[i];
        j++;
    }
    temp[pos].key = key;
    memset(temp[pos].value, 0, VALUE_SIZE);
    strncpy(temp[pos].value, value, VALUE_SIZE-1);

    int split = LEAF_ORDER/2;

    uint64_t new_pn = alloc_page();
    Page new_p;
    memset(&new_p, 0, PAGE_SIZE);

    old.leaf.hdr.num_keys = split;
    for(int i=0;i<split;i++){
        old.leaf.records[i]= temp[i];
    }
    //old를 반갈죽햇으니까 나머지 반은 0으로 채우기위해
    for(int i=split; i<LEAF_ORDER-1; i++){
        memset(&old.leaf.records[i], 0, sizeof(Record));
    }

    new_p.leaf.hdr.is_leaf=1;
    new_p.leaf.hdr.num_keys=LEAF_ORDER-split; //16
    new_p.leaf.hdr.parent = old.leaf.hdr.parent;

    for(int i=split;i<LEAF_ORDER;i++){
        new_p.leaf.records[i-split] = temp[i];
    }

    new_p.leaf.hdr.special = old.leaf.hdr.special;
    old.leaf.hdr.special = new_pn;

    write_page(lpn, &old);
    write_page(new_pn, &new_p);

    insert_into_parent(lpn, new_p.leaf.records[0].key, new_pn);
    
}

//새루트 생성 (트리 높이 +1) 부모가 없고 노드가 꽉찼을때 호출함
static void insert_new_root(uint64_t left, int64_t key, uint64_t right){
    uint64_t r = alloc_page();
    Page p ;
    memset(&p, 0, PAGE_SIZE);
    p.internal.hdr.is_leaf=0;
    p.internal.hdr.num_keys=1;
    p.internal.hdr.special=left;
    p.internal.entries[0].key = key;
    p.internal.entries[0].child=right;
    write_page(r,&p);

    Page c;
    read_page(left, &c);
    c.leaf.hdr.parent = r;
    write_page(left, &c);
    read_page(right, &c);
    c.leaf.hdr.parent = r;
    write_page(right, &c);
    set_root(r);
}

//리프가 꽉차서 쪼개졋을떄 부모에 구분키를 올리는 함수
static void insert_into_internal(uint64_t ppn, int left_idx, int64_t key, uint64_t right){ //left idx 분리된 왼쪽자식이
    Page p;
    read_page(ppn, &p);
    int n = p.internal.hdr.num_keys;

    
    int ins = left_idx +1;
    for(int i=n;i>ins;i--){
        p.internal.entries[i]=p.internal.entries[i-1];
    }
    p.internal.entries[ins].key=key;
    p.internal.entries[ins].child=right;
    p.internal.hdr.num_keys++;
    write_page(ppn, &p);

    //오른쪽의 부모 설정
    Page c;
    read_page(right, &c);
    c.leaf.hdr.parent = ppn;
    write_page(right, &c);
} 

static void insert_internal_split(uint64_t ppn, int left_idx, int64_t key, uint64_t right){ //얘도 노드에 꽉차서 부모에 올렷는데 문제가 부모도꽉찬경우인가?
    Page old;
    read_page(ppn, &old);
    int n = old.internal.hdr.num_keys; //248

    int64_t tk[INTERNAL_ORDER]; //249개
    uint64_t tp[INTERNAL_ORDER+1];

    tp[0] = old.internal.hdr.special;
    for(int i=0; i<n;i++){
        tk[i] = old.internal.entries[i].key;
        tp[i+1] = old.internal.entries[i].child;
    }

    int ins = left_idx+1;
    for(int i =n; i>ins; i--){
        tk[i] = tk[i-1];
        tp[i+1] = tp[i];
    }
    tk[ins] = key;
    tp[ins+1] = right;
    int total = n+1;
    
    int mid = (INTERNAL_ORDER+1) /2 -1; //124
    int64_t k_up = tk[mid]; //올라갈 키
    memset(&old.internal.entries, 0, sizeof(Entry) * (INTERNAL_ORDER-1));
    old.internal.hdr.special = tp[0];
    old.internal.hdr.num_keys = mid;
    for(int i=0;i<mid; i++){
        
        old.internal.entries[i].key = tk[i];
        old.internal.entries[i].child = tp[i+1];
    }

    uint64_t new_pn = alloc_page();
    Page new_p;
    memset(&new_p, 0, PAGE_SIZE);
    new_p.internal.hdr.is_leaf=0;
    new_p.internal.hdr.parent=old.internal.hdr.parent;
    new_p.internal.hdr.special=tp[mid+1];
    new_p.internal.hdr.num_keys = total-mid-1; //124
    for(int i=mid+1;i<total;i++){
        new_p.internal.entries[i-mid-1].key = tk[i];
        new_p.internal.entries[i-mid-1].child = tp[i+1];
    }
    write_page(ppn, &old);
    write_page(new_pn, &new_p);

    Page c;
    read_page(new_p.internal.hdr.special, &c);
    c.leaf.hdr.parent = new_pn;
    write_page(new_p.internal.hdr.special, &c);
    for(int i=0;i<(int)new_p.internal.hdr.num_keys;i++){
        read_page(new_p.internal.entries[i].child, &c);
        c.leaf.hdr.parent = new_pn;
        write_page(new_p.internal.entries[i].child, &c);
    }
    insert_into_parent(ppn, k_up, new_pn);
}


static void insert_into_parent(uint64_t left, int64_t key, uint64_t right){ //왼쪽 자식의 페이지번호, 오른쪽 자식의 페이지번호
    Page lp; //key는 구분자로 올릴 키값
    read_page(left, &lp); //왼쪽자식을 lp변수에 적어
    uint64_t ppn = lp.leaf.hdr.parent;

    if(left == root_pn){ //쪼갠게 루트엿을떄
        insert_new_root(left, key, right);
        return;
    }

    Page par;
    read_page(ppn, &par);
    int left_idx = -1;
    if(par.internal.hdr.special!=left){ 
        for(int i=0;i<(int)par.internal.hdr.num_keys;i++){
            if(par.internal.entries[i].child==left){
                left_idx=i;
                break;
            }
        }
    }

    if((int)par.internal.hdr.num_keys < INTERNAL_ORDER-1)
        insert_into_internal(ppn, left_idx, key,right); //이게 오른쪽자식노드를 부모에 연결하고 구분자도 올리는 함수
    else
        insert_internal_split(ppn, left_idx, key, right);
    

}

int db_insert(int64_t key, char *value){ //아직
    char *dup = db_find(key); //리프에 잇는지 확인하고 잇으면 안넣기
    if (dup){
        free(dup);
        return -1;
    }
    if(root_pn==0){
        start_new_tree(key, value);
        return 0;
    }
    uint64_t lpn = find_leaf(key);
    Page p;
    read_page(lpn, &p);

    if((int)p.leaf.hdr.num_keys < LEAF_ORDER -1)
        insert_into_leaf(lpn, key, value);
    else
        insert_leaf_split(lpn, key, value);

    return 0;
}

//삭제

static void delete_entry(uint64_t pn, int64_t key);

static void remove_leaf_key(Page *p, int64_t key){
    int i=0;
    while(i<(int)p->leaf.hdr.num_keys && p->leaf.records[i].key !=key)i++;
    for(int j=i; j<(int)p->leaf.hdr.num_keys-1; j++){
        p->leaf.records[j]= p->leaf.records[j+1];
    }
    p->leaf.hdr.num_keys--;
    memset(&p->leaf.records[p->leaf.hdr.num_keys],0, sizeof(Record));
}


static void remove_internal_key(Page *p, int64_t key){
    int i=0;
    while(i<(int)p->internal.hdr.num_keys && p->internal.entries[i].key !=key)i++;
    for(int j=i; j<(int)p->internal.hdr.num_keys-1;j++){
        p->internal.entries[j] = p->internal.entries[j+1];
    }
    p->internal.hdr.num_keys--;
    memset(&p->internal.entries[p->internal.hdr.num_keys],0,sizeof(Entry));

}

static void adjust_root(uint64_t rpn){
    Page p;
    read_page(rpn, &p);
    if(p.leaf.hdr.num_keys >0 )return;

    if(p.leaf.hdr.is_leaf){
        set_root(0);
    }else{
        uint64_t new_root = p.internal.hdr.special; //맨 왼쪽 자식을 부모로
        set_root(new_root);
        Page c;
        read_page(new_root, &c); //키가 0개면 자식이 1개 니까 그놈이 올라오면댐
        c.leaf.hdr.parent = 0;
        write_page(new_root, &c);
    }
    free_page(rpn);
}
static int get_child_idx(uint64_t ppn, uint64_t child){
    Page p;
    read_page(ppn, &p);
    if(p.internal.hdr.special == child) return -1;
    for(int i=0; i<(int)p.internal.hdr.num_keys; i++){
        if(p.internal.entries[i].child == child) return i;
    }
    return -1;
}

//npn 현재노드, nbpn 이웃노드, n_idx 인덱스, kp 부모키 , ppn 부모 페이지 
static void coalesce(uint64_t npn, uint64_t nbpn,int n_idx, int64_t kp, uint64_t ppn){
    if(n_idx==-1){ 
        uint64_t t =npn;
        npn = nbpn;
        nbpn=t;
    } //npn 이 오른쪽 nbpn을 왼쪽을 맞추기 위함

    Page nb, n;
    read_page(nbpn, &nb); //nb는 왼쪽
    read_page(npn, &n); //n은 오른쪽
    
    if(nb.leaf.hdr.is_leaf){
        int nb_n = nb.leaf.hdr.num_keys;
        for(int i=0;i<(int)n.leaf.hdr.num_keys;i++){
            nb.leaf.records[nb_n+i] = n.leaf.records[i];
        }
        nb.leaf.hdr.num_keys +=n.leaf.hdr.num_keys;
        nb.leaf.hdr.special =n.leaf.hdr.special; //리프노드들을 합쳐서 이리된거야 special이 다음 리프노드를 가리키자나 리프는
    }else{ //이거는 리프가 아니라 내부노드를 합치는 거겠지?
        int nb_n = nb.internal.hdr.num_keys;
        nb.internal.entries[nb_n].key = kp;// 마지막보다 +1에서 의 위치야 음.. 
        nb.internal.entries[nb_n].child = n.internal.hdr.special;
        nb_n++;
        for(int i=0; i<(int)n.internal.hdr.num_keys;i++){
            nb.internal.entries[nb_n+i]= n.internal.entries[i]; //뭐 이어받는함수겟지 당연히
        }
        nb.internal.hdr.num_keys = nb_n+n.internal.hdr.num_keys;

        Page c;
        read_page(n.internal.hdr.special, &c);
        c.leaf.hdr.parent = nbpn; write_page(n.internal.hdr.special, &c);
        for(int i=0;i<(int)n.internal.hdr.num_keys;i++){
            read_page(n.internal.entries[i].child, &c);
            c.leaf.hdr.parent = nbpn; write_page(n.internal.entries[i].child,&c);
        }
    }

    write_page(nbpn, &nb);
    free_page(npn);
    delete_entry(ppn, kp);
}

static void redistribute(uint64_t npn, uint64_t nbpn, int n_idx, int kpi, int64_t kp, uint64_t ppn){ //기본적으로 npn이 오른쪽임
    Page n, nb, par;
    read_page(npn, &n);
    read_page(nbpn, &nb);
    read_page(ppn, &par);

    if(n.leaf.hdr.is_leaf){
        if(n_idx==-1){
            n.leaf.records[n.leaf.hdr.num_keys] = nb.leaf.records[0]; //빌려오기
            n.leaf.hdr.num_keys++; //빌려왓으니까 개수 늘렷다고 표시하고
            for(int i=0;i<(int)nb.leaf.hdr.num_keys-1;i++){
                nb.leaf.records[i] = nb.leaf.records[i+1]; //nb[0] 빌려줫자나? 그러니까 앞으로 댕기고
            }
            nb.leaf.hdr.num_keys--; //개수가줄어든거 표시하고
            par.internal.entries[kpi].key = nb.leaf.records[0].key; //빌려줫으면 빌려준애를 구분자로 부모에 올려야함
        }else{
            for(int i=n.leaf.hdr.num_keys; i>0; i--) //
                n.leaf.records[i] = n.leaf.records[i-1]; //[1] 에 [0] 넣기 뒤로 밀어서 n.leaf.records[0] 번 자리 만들어주고
            n.leaf.records[0] = nb.leaf.records[nb.leaf.hdr.num_keys-1]; //이웃에서 빌려온거를 삽ㅇ비
            n.leaf.hdr.num_keys++;
            nb.leaf.hdr.num_keys--;
            par.internal.entries[kpi].key = n.leaf.records[0].key;
        }
    }else{
        if(n_idx==-1){ //이때는 npn이 왼쪽인거고
            n.internal.entries[n.internal.hdr.num_keys].key=kp; //내부노드일때는 재분배할때 부모에서 구분자를 가져오는것 그리고 이웃에서 첫번쨰값을 구분자로올리고
            n.internal.entries[n.internal.hdr.num_keys].child=nb.internal.hdr.special; //구분자 내릴떄 이웃의 special이 자식이됨
            n.internal.hdr.num_keys++;

            Page c;
            read_page(nb.internal.hdr.special, &c);
            c.leaf.hdr.parent = npn; write_page(nb.internal.hdr.special, &c);

            par.internal.entries[kpi].key = nb.internal.entries[0].key;
            nb.internal.hdr.special = nb.internal.entries[0].child;
            for(int i=0;i<(int)nb.internal.hdr.num_keys-1;i++)
                nb.internal.entries[i] = nb.internal.entries[i+1];
            nb.internal.hdr.num_keys--;
        }else{
            for(int i=n.internal.hdr.num_keys; i>0;i--){
                n.internal.entries[i]=n.internal.entries[i-1];
            }
            n.internal.entries[0].key=kp;
            n.internal.entries[0].child = n.internal.hdr.special;
            n.internal.hdr.special = nb.internal.entries[nb.internal.hdr.num_keys-1].child;
            n.internal.hdr.num_keys++;

            Page c;
            read_page(n.internal.hdr.special, &c);
            c.leaf.hdr.parent = npn; write_page(n.internal.hdr.special, &c);

            par.internal.entries[kpi].key = nb.internal.entries[nb.internal.hdr.num_keys-1].key;
            nb.internal.hdr.num_keys--;
        }
    }

    write_page(npn,&n);
    write_page(nbpn ,&nb);
    write_page(ppn,&par);


}

static void delete_entry(uint64_t pn, int64_t key){
    Page p;
    read_page(pn, &p);

    if(p.leaf.hdr.is_leaf)remove_leaf_key(&p, key);
    else remove_internal_key(&p, key);
    write_page(pn, &p);

    if(pn == root_pn){
        adjust_root(pn);
        return;
    }

    int min_keys;
    if(p.leaf.hdr.is_leaf)min_keys=LEAF_ORDER/2;
    else min_keys=124;

    if((int)p.leaf.hdr.num_keys>=min_keys)return;

    uint64_t ppn = p.leaf.hdr.parent;
    Page par;
    read_page(ppn, &par);
    int n_idx = get_child_idx(ppn, pn); //뭐노? pn이 부모에서 몇번쨰 자식인지 찾는것 ppn이 부모 pn자식인데 

    uint64_t nbpn;
    int kpi;
    int64_t kpv;

    if(n_idx==-1){
        nbpn = par.internal.entries[0].child;
        kpi = 0;
        kpv = par.internal.entries[0].key;
    }else{
        if(n_idx==0)nbpn = par.internal.hdr.special;
        else nbpn=par.internal.entries[n_idx-1].child;

        kpi = n_idx;
        kpv = par.internal.entries[n_idx].key;
    }

    Page nb;
    read_page(nbpn, &nb);

    int can_merge;
    if(p.leaf.hdr.is_leaf)can_merge = ((int)p.leaf.hdr.num_keys + (int)nb.leaf.hdr.num_keys <=LEAF_ORDER-1); //리프노드일때 합칠수잇냐 
    else can_merge = ((int)p.internal.hdr.num_keys+(int)nb.internal.hdr.num_keys+1 <=INTERNAL_ORDER-1); //내부노드일때 합칠수잇냐
    //can_merge가 true나 false가되겟지
    if(can_merge)coalesce(pn, nbpn, n_idx,kpv,ppn); //ㅇㅇ
    else redistribute(pn,nbpn, n_idx, kpi,kpv, ppn);
}

int db_delete(int64_t key){
    uint64_t lpn = find_leaf(key); //키에 해당하는 리프 페이지 번호
    if(lpn==0)return -1; //없으면 -1 리턴 0은 헤더 페이지인데 0을 돌려줫다는건없다는의미

    Page p;
    read_page(lpn, &p); //리프 페이지 읽어서p 에 저장
    int found =0;
    for(int i=0;i<(int)p.leaf.hdr.num_keys;i++){
        if(p.leaf.records[i].key==key){
            found=1;
            break;
        }
    }
    if(!found) return -1;
    
    delete_entry(lpn,key);
    return 0;
}

void print_tree(void) {
    if (root_pn == 0) { printf("Empty tree.\n"); return; }

    uint64_t queue[4096];
    int front = 0, rear = 0;
    queue[rear++] = root_pn;

    while (front < rear) {
        int sz = rear - front;
        for (int l = 0; l < sz; l++) {
            uint64_t pn = queue[front++];
            Page p;
            read_page(pn, &p);
            printf("[");
            if (p.leaf.hdr.is_leaf) {
                for (int i = 0; i < (int)p.leaf.hdr.num_keys; i++) {
                    if (i) printf(" ");
                    printf("%lld", (long long)p.leaf.records[i].key);
                }
            } else {
                if (rear < 4090) queue[rear++] = p.internal.hdr.special;
                for (int i = 0; i < (int)p.internal.hdr.num_keys; i++) {
                    if (i) printf(" ");
                    printf("%lld", (long long)p.internal.entries[i].key);
                    if (rear < 4090) queue[rear++] = p.internal.entries[i].child;
                }
            }
            printf("] ");
        }
        printf("\n");
    }
}
