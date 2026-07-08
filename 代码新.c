#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define STUDENT_ID_LEN 13
#define NAME_LEN 32
#define COLLEGE_LEN 64
#define COURSE_ID_LEN 9
#define COURSE_NAME_LEN 128
#define SEMESTER_LEN 7
#define DATE_LEN 11

typedef struct
{
    char student_id[STUDENT_ID_LEN];
    char name[NAME_LEN];
    char college[COLLEGE_LEN];
    char course_id[COURSE_ID_LEN];
    char course_name[COURSE_NAME_LEN];
    float credit;
    char semester[SEMESTER_LEN];
    char date[DATE_LEN];
    int score;
} CourseRecord;

typedef struct DListNode
{
    CourseRecord *data;
    struct DListNode *prev;
    struct DListNode *next;
} DListNode;

typedef struct
{
    DListNode *head;
    DListNode *tail;
    int size;
} DoublyLinkedList;

typedef struct AVLNode
{
    CourseRecord *data;
    struct AVLNode *left;
    struct AVLNode *right;
    int height;
} AVLNode;

typedef struct
{
    AVLNode *root;
    int size;
} AVLTree;

typedef struct HashNode
{
    CourseRecord *data;
    struct HashNode *next;
} HashNode;

typedef struct
{
    HashNode **buckets;
    int bucket_count;
    int size;
} HashTable;

DoublyLinkedList g_list;
AVLTree g_avl;
HashTable g_hash;
CourseRecord **g_all_records = NULL;
int g_total_count = 0;

int compare_key(const CourseRecord *a, const CourseRecord *b)
{
    int cmp = strcmp(a->student_id, b->student_id);
    if (cmp != 0)
        return cmp;
    return strcmp(a->course_id, b->course_id);
}

void print_record(const CourseRecord *r)
{
    printf("%-12s %-8s %-16s %-20s %4.1f  %s  %s  %3d\n",
           r->student_id, r->course_id, r->name, r->course_name,
           r->credit, r->semester, r->date, r->score);
}

void list_init(DoublyLinkedList *list)
{
    list->head = (DListNode *)malloc(sizeof(DListNode));
    list->tail = (DListNode *)malloc(sizeof(DListNode));
    list->head->next = list->tail;
    list->head->prev = NULL;
    list->tail->prev = list->head;
    list->tail->next = NULL;
    list->size = 0;
}

void list_clear(DoublyLinkedList *list)
{
    DListNode *curr;
    DListNode *next;
    curr = list->head->next;
    while (curr != list->tail)
    {
        next = curr->next;
        free(curr->data);
        free(curr);
        curr = next;
    }
    list->head->next = list->tail;
    list->tail->prev = list->head;
    list->size = 0;
}

void list_destroy(DoublyLinkedList *list)
{
    list_clear(list);
    free(list->head);
    free(list->tail);
}

int list_insert(DoublyLinkedList *list, CourseRecord *data)
{
    DListNode *curr;
    curr = list->head->next;
    while (curr != list->tail)
    {
        if (strcmp(curr->data->student_id, data->student_id) == 0 &&
            strcmp(curr->data->course_id, data->course_id) == 0)
        {
            return 0;
        }
        curr = curr->next;
    }
    DListNode *node = (DListNode *)malloc(sizeof(DListNode));
    node->data = data;
    DListNode *prev = list->tail->prev;
    prev->next = node;
    node->prev = prev;
    node->next = list->tail;
    list->tail->prev = node;
    list->size++;
    return 1;
}

int list_delete(DoublyLinkedList *list, const char *sid, const char *cid)
{
    DListNode *curr;
    curr = list->head->next;
    while (curr != list->tail)
    {
        if (strcmp(curr->data->student_id, sid) == 0 &&
            strcmp(curr->data->course_id, cid) == 0)
        {
            curr->prev->next = curr->next;
            curr->next->prev = curr->prev;
            free(curr->data);
            free(curr);
            list->size--;
            return 1;
        }
        curr = curr->next;
    }
    return 0;
}

CourseRecord *list_find(const DoublyLinkedList *list, const char *sid, const char *cid)
{
    DListNode *curr;
    curr = list->head->next;
    while (curr != list->tail)
    {
        if (strcmp(curr->data->student_id, sid) == 0 &&
            strcmp(curr->data->course_id, cid) == 0)
        {
            return curr->data;
        }
        curr = curr->next;
    }
    return NULL;
}

void list_traverse(const DoublyLinkedList *list)
{
    DListNode *curr;
    curr = list->head->next;
    while (curr != list->tail)
    {
        print_record(curr->data);
        curr = curr->next;
    }
}

int max_int(int a, int b) { return a > b ? a : b; }
int height(AVLNode *n) { return n ? n->height : 0; }
int balance_factor(AVLNode *n) { return n ? height(n->left) - height(n->right) : 0; }

AVLNode *create_avl_node(CourseRecord *data)
{
    AVLNode *n = (AVLNode *)malloc(sizeof(AVLNode));
    n->data = data;
    n->left = n->right = NULL;
    n->height = 1;
    return n;
}

AVLNode *rotate_right(AVLNode *y)
{
    AVLNode *x = y->left;
    AVLNode *T2 = x->right;
    x->right = y;
    y->left = T2;
    y->height = max_int(height(y->left), height(y->right)) + 1;
    x->height = max_int(height(x->left), height(x->right)) + 1;
    return x;
}

AVLNode *rotate_left(AVLNode *x)
{
    AVLNode *y = x->right;
    AVLNode *T2 = y->left;
    y->left = x;
    x->right = T2;
    x->height = max_int(height(x->left), height(x->right)) + 1;
    y->height = max_int(height(y->left), height(y->right)) + 1;
    return y;
}

CourseRecord *avl_find_private(AVLNode *node, const char *sid, const char *cid)
{
    CourseRecord key;
    int cmp;
    if (!node)
        return NULL;
    strcpy(key.student_id, sid);
    strcpy(key.course_id, cid);
    cmp = compare_key(&key, node->data);
    if (cmp < 0)
        return avl_find_private(node->left, sid, cid);
    if (cmp > 0)
        return avl_find_private(node->right, sid, cid);
    return node->data;
}

CourseRecord *avl_find(const AVLTree *tree, const char *sid, const char *cid)
{
    if (!tree)
        return NULL;
    return avl_find_private(tree->root, sid, cid);
}

AVLNode *avl_insert_private(AVLNode *node, CourseRecord *data, int *inserted)
{
    int cmp, bf;
    if (!node)
    {
        *inserted = 1;
        return create_avl_node(data);
    }
    cmp = compare_key(data, node->data);
    if (cmp < 0)
        node->left = avl_insert_private(node->left, data, inserted);
    else if (cmp > 0)
        node->right = avl_insert_private(node->right, data, inserted);
    else
    {
        *inserted = 0;
        return node;
    }

    node->height = max_int(height(node->left), height(node->right)) + 1;
    bf = balance_factor(node);

    if (bf > 1 && compare_key(data, node->left->data) < 0)
        return rotate_right(node);
    if (bf < -1 && compare_key(data, node->right->data) > 0)
        return rotate_left(node);
    if (bf > 1 && compare_key(data, node->left->data) > 0)
    {
        node->left = rotate_left(node->left);
        return rotate_right(node);
    }
    if (bf < -1 && compare_key(data, node->right->data) < 0)
    {
        node->right = rotate_right(node->right);
        return rotate_left(node);
    }
    return node;
}

AVLNode *find_min(AVLNode *node)
{
    while (node && node->left)
        node = node->left;
    return node;
}

AVLNode *avl_delete_private(AVLNode *node, const char *sid, const char *cid, int *deleted)
{
    CourseRecord key;
    int cmp, bf;
    if (!node)
    {
        *deleted = 0;
        return NULL;
    }
    strcpy(key.student_id, sid);
    strcpy(key.course_id, cid);
    cmp = compare_key(&key, node->data);
    if (cmp < 0)
        node->left = avl_delete_private(node->left, sid, cid, deleted);
    else if (cmp > 0)
        node->right = avl_delete_private(node->right, sid, cid, deleted);
    else
    {
        *deleted = 1;
        if (!node->left || !node->right)
        {
            AVLNode *temp = node->left ? node->left : node->right;
            free(node->data);
            free(node);
            return temp;
        }
        else
        {
            AVLNode *temp = find_min(node->right);
            node->data = temp->data;
            node->right = avl_delete_private(node->right, temp->data->student_id, temp->data->course_id, deleted);
        }
    }
    if (!node)
        return NULL;
    node->height = max_int(height(node->left), height(node->right)) + 1;
    bf = balance_factor(node);
    if (bf > 1 && balance_factor(node->left) >= 0)
        return rotate_right(node);
    if (bf > 1 && balance_factor(node->left) < 0)
    {
        node->left = rotate_left(node->left);
        return rotate_right(node);
    }
    if (bf < -1 && balance_factor(node->right) <= 0)
        return rotate_left(node);
    if (bf < -1 && balance_factor(node->right) > 0)
    {
        node->right = rotate_right(node->right);
        return rotate_left(node);
    }
    return node;
}

void avl_destroy_private(AVLNode *node)
{
    if (!node)
        return;
    avl_destroy_private(node->left);
    avl_destroy_private(node->right);
    free(node->data);
    free(node);
}

void avl_traverse_private(AVLNode *node)
{
    if (!node)
        return;
    avl_traverse_private(node->left);
    print_record(node->data);
    avl_traverse_private(node->right);
}

void avl_init(AVLTree *tree)
{
    tree->root = NULL;
    tree->size = 0;
}

void avl_destroy(AVLTree *tree)
{
    avl_destroy_private(tree->root);
    tree->root = NULL;
    tree->size = 0;
}

int avl_insert(AVLTree *tree, CourseRecord *data)
{
    int inserted = 0;
    if (!tree || !data)
        return 0;
    if (avl_find(tree, data->student_id, data->course_id))
        return 0;
    tree->root = avl_insert_private(tree->root, data, &inserted);
    if (inserted)
        tree->size++;
    return inserted;
}

int avl_delete(AVLTree *tree, const char *sid, const char *cid)
{
    int deleted = 0;
    if (!tree)
        return 0;
    tree->root = avl_delete_private(tree->root, sid, cid, &deleted);
    if (deleted)
        tree->size--;
    return deleted;
}

void avl_traverse(const AVLTree *tree)
{
    if (!tree)
        return;
    avl_traverse_private(tree->root);
}

unsigned int hash_func(const char *sid, const char *cid, int bucket_count)
{
    unsigned int hash = 0;
    while (*sid)
        hash = (hash << 5) + *sid++;
    while (*cid)
        hash = (hash << 5) + *cid++;
    return hash % bucket_count;
}

CourseRecord *hash_find(const HashTable *table, const char *sid, const char *cid)
{
    int idx;
    HashNode *curr;
    if (!table)
        return NULL;
    idx = hash_func(sid, cid, table->bucket_count);
    curr = table->buckets[idx];
    while (curr)
    {
        if (strcmp(curr->data->student_id, sid) == 0 &&
            strcmp(curr->data->course_id, cid) == 0)
        {
            return curr->data;
        }
        curr = curr->next;
    }
    return NULL;
}

void hash_init(HashTable *table, int bucket_count)
{
    int i;
    table->bucket_count = bucket_count;
    table->buckets = (HashNode **)calloc(bucket_count, sizeof(HashNode *));
    table->size = 0;
}

void hash_destroy(HashTable *table)
{
    int i;
    if (!table)
        return;
    for (i = 0; i < table->bucket_count; i++)
    {
        HashNode *curr = table->buckets[i];
        while (curr)
        {
            HashNode *next = curr->next;
            free(curr->data);
            free(curr);
            curr = next;
        }
    }
    free(table->buckets);
    table->size = 0;
}

int hash_insert(HashTable *table, CourseRecord *data)
{
    int idx;
    HashNode *node;
    if (!table || !data)
        return 0;
    if (hash_find(table, data->student_id, data->course_id))
        return 0;
    idx = hash_func(data->student_id, data->course_id, table->bucket_count);
    node = (HashNode *)malloc(sizeof(HashNode));
    node->data = data;
    node->next = table->buckets[idx];
    table->buckets[idx] = node;
    table->size++;
    return 1;
}

int hash_delete(HashTable *table, const char *sid, const char *cid)
{
    int idx;
    HashNode *curr;
    HashNode *prev = NULL;
    if (!table)
        return 0;
    idx = hash_func(sid, cid, table->bucket_count);
    curr = table->buckets[idx];
    while (curr)
    {
        if (strcmp(curr->data->student_id, sid) == 0 &&
            strcmp(curr->data->course_id, cid) == 0)
        {
            if (prev)
                prev->next = curr->next;
            else
                table->buckets[idx] = curr->next;
            free(curr->data);
            free(curr);
            table->size--;
            return 1;
        }
        prev = curr;
        curr = curr->next;
    }
    return 0;
}

void hash_traverse(const HashTable *table)
{
    int i;
    if (!table)
        return;
    for (i = 0; i < table->bucket_count; i++)
    {
        HashNode *curr = table->buckets[i];
        while (curr)
        {
            print_record(curr->data);
            curr = curr->next;
        }
    }
}

int save_to_csv(const char *filename)
{
    FILE *fp = fopen(filename, "w");
    DListNode *curr;
    if (!fp)
        return 0;
    fprintf(fp, "学号,姓名,学院,课程编号,课程名称,学分,选课学期,选课日期,成绩\n");
    curr = g_list.head->next;
    while (curr != g_list.tail)
    {
        CourseRecord *r = curr->data;
        fprintf(fp, "%s,%s,%s,%s,%s,%.1f,%s,%s,%d\n",
                r->student_id, r->name, r->college, r->course_id,
                r->course_name, r->credit, r->semester, r->date, r->score);
        curr = curr->next;
    }
    fclose(fp);
    return 1;
}

int load_from_csv(const char *filename)
{
    FILE *fp;
    char line[1024];
    int capacity = 100;
    int i;
    fp = fopen(filename, "r");
    if (!fp)
        return 0;
    if (!fgets(line, sizeof(line), fp))
    {
        fclose(fp);
        return 0;
    }
    g_all_records = NULL;
    g_total_count = 0;
    g_all_records = (CourseRecord **)malloc(capacity * sizeof(CourseRecord *));
    while (fgets(line, sizeof(line), fp))
    {
        CourseRecord *r = (CourseRecord *)malloc(sizeof(CourseRecord));
        char *token = strtok(line, ",\n");
        if (g_total_count >= capacity)
        {
            capacity *= 2;
            g_all_records = (CourseRecord **)realloc(g_all_records, capacity * sizeof(CourseRecord *));
        }
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->student_id, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->name, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->college, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->course_id, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->course_name, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        r->credit = atof(token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->semester, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        strcpy(r->date, token);
        token = strtok(NULL, ",\n");
        if (!token)
        {
            free(r);
            continue;
        }
        r->score = atoi(token);
        g_all_records[g_total_count++] = r;
    }
    fclose(fp);
    list_init(&g_list);
    avl_init(&g_avl);
    hash_init(&g_hash, g_total_count * 2 + 10);
    for (i = 0; i < g_total_count; i++)
    {
        CourseRecord *r = (CourseRecord *)malloc(sizeof(CourseRecord));
        memcpy(r, g_all_records[i], sizeof(CourseRecord));
        list_insert(&g_list, r);
        avl_insert(&g_avl, r);
        hash_insert(&g_hash, r);
    }
    return 1;
}

int generate_data(const char *filename, int count)
{
    const char *names[] = {"张伟","王芳","李明","刘洋","陈静","杨帆","赵磊","黄丽","周强","吴敏",
                           "徐峰","孙悦","马超","朱琳","胡军","郭涛","林峰","何雪","高翔","罗杰"};
    const char *colleges[] = {"计算机学院","电子信息学院","数学学院","经管学院","外国语学院","土木学院"};
    const char *courses[] = {"数据结构","操作系统","计算机网络","数据库","软件工程","人工智能","机器学习","编译原理","组成原理","算法分析"};
    const char *course_ids[] = {"CS300101","CS300102","CS300103","CS300104","CS300105","CS300106","CS300107","CS300108","CS300109","CS300110"};
    float credits[] = {3.5,3.0,3.0,3.5,3.0,3.0,3.5,3.0,3.5,3.0};
    FILE *fp;
    int i;
    srand((unsigned)time(NULL));
    fp = fopen(filename, "w");
    if (!fp)
        return 0;
    fprintf(fp, "学号,姓名,学院,课程编号,课程名称,学分,选课学期,选课日期,成绩\n");
    for (i = 0; i < count; i++)
    {
        int year = 2024 + rand() % 3;
        int sem = rand() % 2 + 1;
        int month = rand() % 12 + 1;
        int day = rand() % 28 + 1;
        int cid = rand() % 10;
        fprintf(fp, "2024%04d,%s,%s,%s,%s,%.1f,%d-%02d,%d-%02d-%02d,%d\n",
                i+1, names[rand()%20], colleges[rand()%6], course_ids[cid], courses[cid],
                credits[cid], year,sem, year,month,day, rand()%101);
    }
    fclose(fp);
    return 1;
}

typedef struct
{
    char course_name_keyword[128];
    char semester[7];
    int score_min;
    int score_max;
    int use_score_filter;
    char college[64];
} FilterCriteria;

CourseRecord **filter_records(const FilterCriteria *criteria, int *result_count)
{
    int i;
    if (!g_all_records || g_total_count == 0)
    {
        *result_count = 0;
        return NULL;
    }
    CourseRecord **result = (CourseRecord **)malloc(g_total_count * sizeof(CourseRecord *));
    *result_count = 0;
    for (i = 0; i < g_total_count; i++)
    {
        CourseRecord *r = g_all_records[i];
        int match = 1;
        if (strlen(criteria->course_name_keyword) > 0)
        {
            if (!strstr(r->course_name, criteria->course_name_keyword))
                match = 0;
        }
        if (strlen(criteria->semester) > 0)
        {
            if (strcmp(r->semester, criteria->semester) != 0)
                match = 0;
        }
        if (criteria->use_score_filter)
        {
            if (r->score < criteria->score_min || r->score > criteria->score_max)
                match = 0;
        }
        if (strlen(criteria->college) > 0)
        {
            if (strcmp(r->college, criteria->college) != 0)
                match = 0;
        }
        if (match)
            result[(*result_count)++] = r;
    }
    return result;
}

int cmp_score_desc(const void *a, const void *b)
{
    CourseRecord *ra = *(CourseRecord **)a;
    CourseRecord *rb = *(CourseRecord **)b;
    if (ra->score != rb->score)
        return rb->score - ra->score;
    return strcmp(ra->student_id, rb->student_id);
}

void sort_records(CourseRecord **records, int count)
{
    if (count > 1)
        qsort(records, count, sizeof(CourseRecord *), cmp_score_desc);
}

typedef struct
{
    char key[128];
    int count;
    float sum;
} StatItem;

int find_or_add(StatItem *items, int *n, const char *key)
{
    int i;
    for (i = 0; i < *n; i++)
    {
        if (strcmp(items[i].key, key) == 0)
            return i;
    }
    strcpy(items[*n].key, key);
    items[*n].count = 0;
    items[*n].sum = 0;
    return (*n)++;
}

void stats_course_enrollment()
{
    StatItem items[100];
    int n = 0;
    int i;
    for (i = 0; i < g_total_count; i++)
    {
        int idx = find_or_add(items, &n, g_all_records[i]->course_name);
        items[idx].count++;
    }
    printf("\n各课程选课人数：\n");
    for (i = 0; i < n; i++)
        printf("%-30s: %d人\n", items[i].key, items[i].count);
}

void stats_college_distribution()
{
    StatItem items[50];
    int n = 0;
    int i;
    for (i = 0; i < g_total_count; i++)
    {
        int idx = find_or_add(items, &n, g_all_records[i]->college);
        items[idx].count++;
    }
    printf("\n各学院选课人数：\n");
    for (i = 0; i < n; i++)
        printf("%-30s: %d人\n", items[i].key, items[i].count);
}

void stats_score_distribution()
{
    int excellent=0,good=0,medium=0,pass=0,fail=0;
    int i;
    for (i = 0; i < g_total_count; i++)
    {
        int s = g_all_records[i]->score;
        if (s>=90) excellent++;
        else if (s>=80) good++;
        else if (s>=70) medium++;
        else if (s>=60) pass++;
        else fail++;
    }
    printf("\n成绩分布：\n优秀:%d 良好:%d 中等:%d 及格:%d 不及格:%d\n",excellent,good,medium,pass,fail);
}

int delete_expired_records()
{
    char base_date[] = "2023-09-01";
    int count=0,i;
    char confirm;
    for (i=0; i<g_total_count; i++)
    {
        if (strcmp(g_all_records[i]->date, base_date)<0) count++;
    }
    if (count==0)
    {
        printf("无过期记录\n");
        return 0;
    }
    printf("删除%d条过期记录？(y/n):",count);
    scanf(" %c",&confirm);
    if (confirm!='y'&&confirm!='Y') return 0;

    CourseRecord **keep = (CourseRecord**)malloc(g_total_count*sizeof(CourseRecord*));
    int keep_cnt=0;
    for (i=0; i<g_total_count; i++)
    {
        if (strcmp(g_all_records[i]->date,base_date)>=0) keep[keep_cnt++]=g_all_records[i];
    }
    list_clear(&g_list);
    avl_destroy(&g_avl);
    hash_destroy(&g_hash);
    free(g_all_records);
    g_all_records=keep;
    g_total_count=keep_cnt;
    list_init(&g_list);
    avl_init(&g_avl);
    hash_init(&g_hash, g_total_count*2+10);
    for (i=0; i<g_total_count; i++)
    {
        CourseRecord *r=(CourseRecord*)malloc(sizeof(CourseRecord));
        memcpy(r,g_all_records[i],sizeof(CourseRecord));
        list_insert(&g_list,r);
        avl_insert(&g_avl,r);
        hash_insert(&g_hash,r);
    }
    printf("删除成功！\n");
    return count;
}

void performance_test()
{
    int i;
    clock_t s,e;
    printf("\n性能测试（10次查找）\n");
    s=clock();
    for (i=0; i<10&&i<g_total_count; i++) list_find(&g_list,g_all_records[i]->student_id,g_all_records[i]->course_id);
    e=clock();
    printf("链表:%.2fms\n",(double)(e-s)/CLOCKS_PER_SEC*1000);

    s=clock();
    for (i=0; i<10&&i<g_total_count; i++) avl_find(&g_avl,g_all_records[i]->student_id,g_all_records[i]->course_id);
    e=clock();
    printf("AVL:%.2fms\n",(double)(e-s)/CLOCKS_PER_SEC*1000);

    s=clock();
    for (i=0; i<10&&i<g_total_count; i++) hash_find(&g_hash,g_all_records[i]->student_id,g_all_records[i]->course_id);
    e=clock();
    printf("哈希:%.2fms\n",(double)(e-s)/CLOCKS_PER_SEC*1000);
}

void show_menu()
{
    printf("\n===== 选课记录管理系统 =====\n");
    printf("1.查看所有 2.插入 3.查找 4.删除 5.改成绩\n");
    printf("6.筛选 7.排序 8.统计 9.删过期 10.性能测试\n");
    printf("11.生成数据 12.保存 0.退出\n");
    printf("请选择：");
}

int main()
{
    int choice;
    printf("===== 校园选课管理系统 =====\n");

    list_init(&g_list);
    avl_init(&g_avl);
    hash_init(&g_hash,100);

    if (load_from_csv("data.csv")) printf("加载成功：%d条\n",g_total_count);
    else printf("无数据，先生成测试数据(11)\n");

    while(1)
    {
        show_menu();
        scanf("%d",&choice);
        getchar();
        if (choice==0)
        {
            save_to_csv("data.csv");
            printf("已保存，退出\n");
            break;
        }
        switch(choice)
        {
        case 1:
            printf("\n学号\t课程号\t姓名\t课程名\t学分\t学期\t日期\t成绩\n");
            list_traverse(&g_list); break;
        case 2:
        {
            CourseRecord *r=(CourseRecord*)malloc(sizeof(CourseRecord));
            printf("学号：");scanf("%s",r->student_id);
            printf("姓名：");scanf("%s",r->name);
            printf("学院：");scanf("%s",r->college);
            printf("课程号：");scanf("%s",r->course_id);
            printf("课程名：");scanf("%s",r->course_name);
            printf("学分：");scanf("%f",&r->credit);
            printf("学期：");scanf("%s",r->semester);
            printf("日期：");scanf("%s",r->date);
            printf("成绩：");scanf("%d",&r->score);
            if (r->score<0||r->score>100){free(r);printf("成绩无效\n");break;}
            if (list_insert(&g_list,r)&&avl_insert(&g_avl,r)&&hash_insert(&g_hash,r))
            {
                g_all_records=(CourseRecord**)realloc(g_all_records,(g_total_count+1)*sizeof(CourseRecord*));
                g_all_records[g_total_count++]=r;
                printf("插入成功\n");
            }else{printf("已存在\n");free(r);}
            break;
        }
        case 3:
        {
            char sid[20],cid[20];
            printf("学号：");scanf("%s",sid);
            printf("课程号：");scanf("%s",cid);
            CourseRecord *r=hash_find(&g_hash,sid,cid);
            if(r)print_record(r);else printf("未找到\n");
            break;
        }
        case 4:
        {
            char sid[20],cid[20];
            int idx=-1,i;
            printf("学号：");scanf("%s",sid);
            printf("课程号：");scanf("%s",cid);
            if(list_delete(&g_list,sid,cid)&&avl_delete(&g_avl,sid,cid)&&hash_delete(&g_hash,sid,cid))
            {
                for(i=0;i<g_total_count;i++)
                {
                    if(!strcmp(g_all_records[i]->student_id,sid)&&!strcmp(g_all_records[i]->course_id,cid))
                    {idx=i;break;}
                }
                if(idx>=0)
                {
                    for(i=idx;i<g_total_count-1;i++)g_all_records[i]=g_all_records[i+1];
                    g_total_count--;
                }
                printf("删除成功\n");
            }else printf("不存在\n");
            break;
        }
        case 5:
        {
            char sid[20],cid[20];
            int s;
            printf("学号：");scanf("%s",sid);
            printf("课程号：");scanf("%s",cid);
            CourseRecord *r=hash_find(&g_hash,sid,cid);
            if(!r){printf("未找到\n");break;}
            printf("当前成绩：%d\n新成绩：",r->score);
            scanf("%d",&s);
            if(s>=0&&s<=100){r->score=s;printf("修改成功\n");}
            else printf("无效\n");
            break;
        }
        case 6:
        {
            FilterCriteria c={0};
            int res_cnt;
            CourseRecord **res;
            char yn;
            printf("课程关键词：");fgets(c.course_name_keyword,128,stdin);c.course_name_keyword[strcspn(c.course_name_keyword,"\n")]=0;
            printf("学期：");fgets(c.semester,7,stdin);c.semester[strcspn(c.semester,"\n")]=0;
            printf("学院：");fgets(c.college,64,stdin);c.college[strcspn(c.college,"\n")]=0;
            printf("按成绩筛选？y/n：");scanf(" %c",&yn);
            if(yn=='y'){c.use_score_filter=1;printf("最低分：");scanf("%d",&c.score_min);printf("最高分：");scanf("%d",&c.score_max);}
            res=filter_records(&c,&res_cnt);
            if(res_cnt==0)printf("无结果\n");
            else {int i;for(i=0;i<res_cnt;i++)print_record(res[i]);}
            free(res);
            break;
        }
        case 7:
        {
            int i;
            CourseRecord **sorted=(CourseRecord**)malloc(g_total_count*sizeof(CourseRecord*));
            memcpy(sorted,g_all_records,g_total_count*sizeof(CourseRecord*));
            sort_records(sorted,g_total_count);
            for(i=0;i<g_total_count;i++)print_record(sorted[i]);
            free(sorted);
            break;
        }
        case 8: stats_course_enrollment();stats_college_distribution();stats_score_distribution();break;
        case 9: delete_expired_records();break;
        case 10: performance_test();break;
        case 11:
        {
            int n;
            printf("生成条数：");scanf("%d",&n);
            if(generate_data("data.csv",n)&&load_from_csv("data.csv"))printf("生成成功：%d条\n",g_total_count);
            break;
        }
        case 12: if(save_to_csv("data.csv"))printf("保存成功\n");break;
        default: printf("无效选项\n");
        }
    }
    list_destroy(&g_list);
    avl_destroy(&g_avl);
    hash_destroy(&g_hash);
    free(g_all_records);
    return 0;
}
