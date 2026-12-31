// ==================== 第一阶段：项目基础搭建 ====================
// 步骤1.1：项目文件 comments/comment_system.c
#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS  /* 兼容 MSVC 的 strcpy/localtime 警告 */
#endif

// 步骤1.2：添加必要的头文件
#include <stdio.h>   // 用于输入输出（printf, scanf, fgets等）
#include <stdlib.h>  // 用于动态内存分配（malloc, free, realloc）
#include <string.h>  // 用于字符串操作（strcpy, strcmp, strlen等）
#include <time.h>    // 用于时间戳生成（time）
#include <limits.h>  // 用于整数边界校验（INT_MIN, INT_MAX）

// 步骤1.3：定义常量
#define MAX_CONTENT_LEN        512  // 评论内容最大长度
#define MAX_AUTHOR_LEN          64  // 作者名称最大长度
#define MAX_DEPTH                3  // 最大嵌套深度（抖音限制3层回复）
#define INIT_CHILDREN_CAPACITY   4  // 初始子节点数组容量
#define MAX_SEARCH_RESULTS     100  // 按作者查找时最多返回的结果数

// ==================== 第二阶段：数据结构定义 ====================

// 步骤2.1：评论节点结构体（多叉树节点）
typedef struct CommentNode {
    // 数据部分
    int id;                        // 评论ID（唯一标识）
    char content[MAX_CONTENT_LEN]; // 评论内容
    char author[MAX_AUTHOR_LEN];   // 作者名称
    time_t timestamp;              // 时间戳
    int likeCount;                 // 点赞数

    // 树结构部分
    struct CommentNode* parent;    // 父节点指针（NULL表示主评论）
    struct CommentNode** children; // 子节点数组（动态分配）
    int childCount;                // 当前子节点数量
    int childCapacity;             // 子节点数组容量
    int depth;                     // 嵌套深度（0表示主评论）
} CommentNode;

// 步骤2.2：评论系统结构体（管理所有评论，森林结构）
typedef struct CommentSystem {
    CommentNode** rootComments; // 主评论数组（森林）
    int rootCount;              // 主评论数量
    int rootCapacity;           // 主评论数组容量
    int nextId;                 // 下一个可用的评论ID
} CommentSystem;

// ==================== 辅助输入与格式化工具 ====================

// 读取一行文本，成功返回 1，遇到 EOF 返回 0
static int readLine(const char* prompt, char* buffer, size_t size) {
    if (prompt != NULL) {
        printf("%s", prompt);
    }
    if (buffer == NULL || size == 0) {
        return 0;
    }
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    buffer[strcspn(buffer, "\n")] = '\0';  // 移除换行符
    return 1;
}

// 读取整数：返回 1 成功，0 表示 EOF，-1 表示输入无效
static int readInt(const char* prompt, int* value) {
    char buffer[32];
    char* end = NULL;
    long parsed;

    if (value == NULL || !readLine(prompt, buffer, sizeof(buffer))) {
        return 0;
    }
    parsed = strtol(buffer, &end, 10);
    if (end == buffer) {  // 空行或没有数字
        return -1;
    }
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
        return -1;
    }
    *value = (int)parsed;
    return 1;
}

// 将时间戳格式化为 YYYY-MM-DD HH:MM:SS
static void formatTimestamp(time_t timestamp, char* buffer, size_t size) {
    struct tm* timeInfo;
    if (buffer == NULL || size == 0) {
        return;
    }
    buffer[0] = '\0';
    timeInfo = localtime(&timestamp);
    if (timeInfo != NULL) {
        strftime(buffer, size, "%Y-%m-%d %H:%M:%S", timeInfo);
    }
}

// 主评论数组扩容（动态数组，失败时保留原数组）
static int ensureRootCapacity(CommentSystem* system) {
    int newCapacity;
    CommentNode** newRoots;

    if (system->rootCount < system->rootCapacity) {
        return 1;
    }
    newCapacity = (system->rootCapacity == 0)
                      ? INIT_CHILDREN_CAPACITY
                      : system->rootCapacity * 2;
    newRoots = (CommentNode**)realloc(
        system->rootComments, (size_t)newCapacity * sizeof(CommentNode*));
    if (newRoots == NULL) {
        printf("内存分配失败！\n");
        return 0;
    }
    system->rootComments = newRoots;
    system->rootCapacity = newCapacity;
    return 1;
}

// 子节点数组扩容（动态数组，保存原指针以防 realloc 失败）
static int ensureChildCapacity(CommentNode* parent) {
    int newCapacity;
    CommentNode** newChildren;

    if (parent->childCount < parent->childCapacity) {
        return 1;
    }
    newCapacity = (parent->childCapacity == 0)
                      ? INIT_CHILDREN_CAPACITY
                      : parent->childCapacity * 2;
    newChildren = (CommentNode**)realloc(
        parent->children, (size_t)newCapacity * sizeof(CommentNode*));
    if (newChildren == NULL) {
        printf("内存分配失败！\n");
        return 0;
    }
    parent->children = newChildren;
    parent->childCapacity = newCapacity;
    return 1;
}

// ==================== 第三阶段：树的基本操作实现 ====================

// 步骤3.1：创建新的评论节点
CommentNode* createCommentNode(int id, const char* content, const char* author) {
    CommentNode* node;
    if (content == NULL || author == NULL) {
        return NULL;
    }

    node = (CommentNode*)malloc(sizeof(CommentNode));
    if (node == NULL) {
        printf("内存分配失败！\n");
        return NULL;
    }

    // 初始化基本字段
    node->id = id;
    strcpy(node->content, content);
    strcpy(node->author, author);
    node->timestamp = time(NULL);
    node->likeCount = 0;

    // 初始化树结构字段（所有指针置 NULL，防止野指针）
    node->parent = NULL;
    node->children = NULL;
    node->childCount = 0;
    node->childCapacity = 0;
    node->depth = 0;
    return node;
}

// 步骤3.2：添加回复（建立父子关系，并检查深度限制）
int addReply(CommentNode* parent, CommentNode* reply) {
    if (parent == NULL || reply == NULL) {
        printf("参数无效，无法添加回复！\n");
        return 0;
    }
    // 检查深度限制：主评论 depth=0，第3层回复 depth=3，第4层将被拒绝
    if (parent->depth >= MAX_DEPTH) {
        printf("超过最大嵌套深度（%d层）！无法添加回复。\n", MAX_DEPTH);
        return 0;
    }
    if (!ensureChildCapacity(parent)) {
        return 0;
    }

    // 建立父子关系，更新深度
    parent->children[parent->childCount] = reply;
    parent->childCount++;
    reply->parent = parent;
    reply->depth = parent->depth + 1;
    printf("回复添加成功！(ID: %d, 层级: %d)\n", reply->id, reply->depth);
    return 1;
}

// 步骤3.3：初始化评论系统
void initCommentSystem(CommentSystem* system) {
    if (system == NULL) {
        return;
    }
    system->rootComments = NULL;
    system->rootCount = 0;
    system->rootCapacity = 0;
    system->nextId = 1;
}

// 添加主评论到系统（森林中的一棵新树）
int addRootComment(CommentSystem* system, CommentNode* comment) {
    if (system == NULL || comment == NULL) {
        printf("参数无效，无法添加主评论！\n");
        return 0;
    }
    if (comment->parent != NULL) {
        printf("该评论不是主评论，无法添加！\n");
        return 0;
    }
    if (!ensureRootCapacity(system)) {
        return 0;
    }

    comment->parent = NULL;
    comment->depth = 0;
    system->rootComments[system->rootCount] = comment;
    system->rootCount++;
    printf("主评论添加成功！(ID: %d)\n", comment->id);
    return 1;
}

// ==================== 第四阶段：树的遍历实现 ====================

// 步骤4.1：前序遍历（显示当前评论，再递归显示子评论）
void displayComment(CommentNode* node, int indent) {
    char timeBuffer[32];
    int i;

    if (node == NULL) {
        return;
    }
    for (i = 0; i < indent; i++) {
        printf("  ");  // 每层缩进2个空格
    }
    formatTimestamp(node->timestamp, timeBuffer, sizeof(timeBuffer));
    printf("[%s] %s (点赞: %d, ID: %d, 层级: %d, 时间: %s)\n",
           node->author,
           node->content,
           node->likeCount,
           node->id,
           node->depth,
           timeBuffer);

    for (i = 0; i < node->childCount; i++) {
        displayComment(node->children[i], indent + 1);
    }
}

// 步骤4.2：后序遍历（先处理子节点，再处理当前节点，用于删除）
void postOrderTraverse(CommentNode* node, void (*visit)(CommentNode*)) {
    int i;
    if (node == NULL || visit == NULL) {
        return;
    }
    for (i = 0; i < node->childCount; i++) {
        postOrderTraverse(node->children[i], visit);
    }
    visit(node);
}

// 步骤4.3：显示所有主评论及其回复
void displayAllComments(CommentSystem* system) {
    int i;
    if (system == NULL || system->rootCount == 0) {
        printf("暂无评论！\n");
        return;
    }

    printf("\n========== 评论列表 ==========\n");
    for (i = 0; i < system->rootCount; i++) {
        printf("\n--- 主评论 %d ---\n", i + 1);
        displayComment(system->rootComments[i], 0);
    }
    printf("\n==============================\n\n");
}

// ==================== 第五阶段：查找操作实现 ====================

// 步骤5.1：深度优先搜索：根据ID查找评论
CommentNode* findCommentById(CommentNode* root, int id) {
    int i;
    if (root == NULL) {
        return NULL;
    }
    if (root->id == id) {
        return root;
    }
    for (i = 0; i < root->childCount; i++) {
        CommentNode* found = findCommentById(root->children[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

// 在整个系统中查找评论
CommentNode* findCommentInSystem(CommentSystem* system, int id) {
    int i;
    if (system == NULL) {
        return NULL;
    }
    for (i = 0; i < system->rootCount; i++) {
        CommentNode* found = findCommentById(system->rootComments[i], id);
        if (found != NULL) {
            return found;
        }
    }
    return NULL;
}

// 步骤5.2：查找某个作者的所有评论（收集到结果数组，最多 maxResults 条）
void findCommentsByAuthor(CommentNode* root,
                          const char* author,
                          CommentNode** results,
                          int* count,
                          int maxResults) {
    int i;
    if (root == NULL || author == NULL || results == NULL || count == NULL ||
        *count >= maxResults) {
        return;
    }
    if (strcmp(root->author, author) == 0) {
        results[*count] = root;
        (*count)++;
    }
    for (i = 0; i < root->childCount && *count < maxResults; i++) {
        findCommentsByAuthor(root->children[i], author, results, count, maxResults);
    }
}

// 显示单条评论的详细信息（供查找功能使用）
static void displayFoundComment(CommentNode* node) {
    char timeBuffer[32];
    formatTimestamp(node->timestamp, timeBuffer, sizeof(timeBuffer));
    printf("\n找到评论：\n");
    printf("  ID：%d\n", node->id);
    printf("  作者：%s\n", node->author);
    printf("  内容：%s\n", node->content);
    printf("  点赞：%d\n", node->likeCount);
    printf("  层级：%d\n", node->depth);
    printf("  时间：%s\n", timeBuffer);
}

// ==================== 第六阶段：删除操作实现 ====================

// 步骤6.1：从父节点的子节点数组中移除指定节点（不释放该节点）
void removeFromParent(CommentNode* parent, CommentNode* child) {
    int index = -1;
    int i;
    if (parent == NULL || child == NULL) {
        return;
    }
    for (i = 0; i < parent->childCount; i++) {
        if (parent->children[i] == child) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        printf("未找到子节点！\n");
        return;
    }
    for (i = index; i < parent->childCount - 1; i++) {
        parent->children[i] = parent->children[i + 1];
    }
    parent->childCount--;
}

// 步骤6.2：删除评论及其所有子评论（级联删除，后序遍历）
void deleteComment(CommentNode* node) {
    int i;
    if (node == NULL) {
        return;
    }
    // 从后往前删除子节点，避免数组前移导致索引错乱
    for (i = node->childCount - 1; i >= 0; i--) {
        deleteComment(node->children[i]);
    }
    // 从父节点中移除当前节点
    if (node->parent != NULL) {
        removeFromParent(node->parent, node);
    }
    if (node->children != NULL) {
        free(node->children);  // 释放子节点数组内存
    }
    free(node);                // 释放节点本身
}

// 步骤6.3：从系统中删除指定ID的评论
int deleteCommentFromSystem(CommentSystem* system, int id) {
    CommentNode* target;
    int i;

    if (system == NULL) {
        return 0;
    }
    target = findCommentInSystem(system, id);
    if (target == NULL) {
        printf("未找到ID为 %d 的评论！\n", id);
        return 0;
    }

    // 如果是主评论，先从主评论数组中移除（避免 deleteComment 重复操作）
    if (target->parent == NULL) {
        for (i = 0; i < system->rootCount; i++) {
            if (system->rootComments[i] == target) {
                int j;
                for (j = i; j < system->rootCount - 1; j++) {
                    system->rootComments[j] = system->rootComments[j + 1];
                }
                system->rootCount--;
                break;
            }
        }
    }

    deleteComment(target);
    printf("评论 %d 及其所有回复已删除！\n", id);
    return 1;
}

// ==================== 第七阶段：统计和辅助功能实现 ====================

// 步骤7.1：统计某个评论及其所有子评论的总数
int countAllComments(CommentNode* root) {
    int count;
    int i;
    if (root == NULL) {
        return 0;
    }
    count = 1;  // 当前节点
    for (i = 0; i < root->childCount; i++) {
        count += countAllComments(root->children[i]);
    }
    return count;
}

// 统计系统中的总评论数
int countTotalComments(CommentSystem* system) {
    int total = 0;
    int i;
    if (system == NULL) {
        return 0;
    }
    for (i = 0; i < system->rootCount; i++) {
        total += countAllComments(system->rootComments[i]);
    }
    return total;
}

// 步骤7.2：计算树的最大深度（叶子节点为1层，空树为0）
int getTreeDepth(CommentNode* root) {
    int maxChildDepth = 0;
    int i;
    if (root == NULL) {
        return 0;
    }
    if (root->childCount == 0) {
        return 1;
    }
    for (i = 0; i < root->childCount; i++) {
        int childDepth = getTreeDepth(root->children[i]);
        if (childDepth > maxChildDepth) {
            maxChildDepth = childDepth;
        }
    }
    return 1 + maxChildDepth;
}

// 统计系统内所有评论树的最大深度
static int getSystemMaxDepth(CommentSystem* system) {
    int maxDepth = 0;
    int i;
    if (system == NULL) {
        return 0;
    }
    for (i = 0; i < system->rootCount; i++) {
        int depth = getTreeDepth(system->rootComments[i]);
        if (depth > maxDepth) {
            maxDepth = depth;
        }
    }
    return maxDepth;
}

// 步骤7.3：给评论点赞
void likeComment(CommentNode* comment) {
    if (comment == NULL) {
        printf("评论不存在！\n");
        return;
    }
    comment->likeCount++;
    printf("评论 %d 点赞成功！当前点赞数：%d\n", comment->id, comment->likeCount);
}

// 步骤7.4：输入评论信息，返回 1 成功，0 表示输入结束（EOF）
int inputCommentInfo(char* content, char* author) {
    if (content == NULL || author == NULL) {
        return 0;
    }
    content[0] = '\0';
    author[0] = '\0';
    if (!readLine("请输入评论内容：", content, MAX_CONTENT_LEN)) {
        return 0;
    }
    if (!readLine("请输入作者名称：", author, MAX_AUTHOR_LEN)) {
        return 0;
    }
    return 1;
}

// ==================== 第八阶段：菜单系统实现 ====================

// 步骤8.1：主菜单
void showMainMenu(void) {
    printf("\n========== 评论系统 ==========\n");
    printf("1. 添加主评论\n");
    printf("2. 添加回复\n");
    printf("3. 显示所有评论\n");
    printf("4. 查找评论\n");
    printf("5. 删除评论\n");
    printf("6. 点赞评论\n");
    printf("7. 统计信息\n");
    printf("0. 退出程序\n");
    printf("================================\n");
}

// 步骤8.2：查找子菜单
void showSearchMenu(void) {
    printf("\n========== 查找评论 ==========\n");
    printf("1. 根据ID查找\n");
    printf("2. 根据作者查找\n");
    printf("0. 返回主菜单\n");
    printf("================================\n");
}

// ==================== 第九阶段：主程序整合 ====================

int main(void) {
    CommentSystem system;
    char content[MAX_CONTENT_LEN];
    char author[MAX_AUTHOR_LEN];
    int choice = 0;
    int subChoice = 0;
    int commentId = 0;
    int parentId = 0;
    int status;
    int i;

    initCommentSystem(&system);
    printf("欢迎使用评论系统！\n");

    for (;;) {
        showMainMenu();
        printf("请选择操作：");
        status = readInt(NULL, &choice);
        if (status == 0) {
            break;  // 输入结束，安全退出
        }
        if (status < 0) {
            printf("无效的选择，请重新输入！\n");
            continue;
        }

        switch (choice) {
        case 1:  // 添加主评论
            if (!inputCommentInfo(content, author)) {
                goto cleanup;
            }
            if (content[0] == '\0' || author[0] == '\0') {
                printf("评论内容和作者名称不能为空！\n");
                break;
            }
            {
                CommentNode* newComment = createCommentNode(
                    system.nextId, content, author);
                if (newComment != NULL && addRootComment(&system, newComment)) {
                    system.nextId++;  // 仅在创建和添加成功后分配ID
                }
            }
            break;

        case 2:  // 添加回复
            printf("请输入父评论ID：");
            status = readInt(NULL, &parentId);
            if (status == 0) {
                goto cleanup;
            }
            if (status < 0) {
                printf("无效的评论ID！\n");
                break;
            }
            {
                CommentNode* parent = findCommentInSystem(&system, parentId);
                if (parent == NULL) {
                    printf("未找到ID为 %d 的评论！\n", parentId);
                    break;
                }
                if (!inputCommentInfo(content, author)) {
                    goto cleanup;
                }
                if (content[0] == '\0' || author[0] == '\0') {
                    printf("评论内容和作者名称不能为空！\n");
                    break;
                }
                {
                    CommentNode* newReply = createCommentNode(
                        system.nextId, content, author);
                    if (newReply != NULL && addReply(parent, newReply)) {
                        system.nextId++;
                    }
                }
            }
            break;

        case 3:  // 显示所有评论
            displayAllComments(&system);
            break;

        case 4:  // 查找评论子菜单
            for (;;) {
                showSearchMenu();
                printf("请选择操作：");
                status = readInt(NULL, &subChoice);
                if (status == 0) {
                    goto cleanup;
                }
                if (status < 0) {
                    printf("无效的选择，请重新输入！\n");
                    continue;
                }
                switch (subChoice) {
                case 1:  // 根据ID查找
                    printf("请输入评论ID：");
                    status = readInt(NULL, &commentId);
                    if (status == 0) {
                        goto cleanup;
                    }
                    if (status < 0) {
                        printf("无效的评论ID！\n");
                        break;
                    }
                    {
                        CommentNode* found = findCommentInSystem(&system, commentId);
                        if (found != NULL) {
                            displayFoundComment(found);
                        } else {
                            printf("未找到ID为 %d 的评论！\n", commentId);
                        }
                    }
                    break;

                case 2:  // 根据作者查找
                    if (!readLine("请输入作者名称：", author, sizeof(author))) {
                        goto cleanup;
                    }
                    {
                        CommentNode* results[MAX_SEARCH_RESULTS];
                        int count = 0;
                        printf("\n%s 的所有评论：\n", author);
                        for (i = 0; i < system.rootCount && count < MAX_SEARCH_RESULTS; i++) {
                            findCommentsByAuthor(system.rootComments[i], author,
                                                 results, &count, MAX_SEARCH_RESULTS);
                        }
                        if (count == 0) {
                            printf("未找到 %s 的评论！\n", author);
                        } else {
                            for (i = 0; i < count; i++) {
                                displayFoundComment(results[i]);
                            }
                            printf("共找到 %d 条评论\n", count);
                        }
                    }
                    break;

                case 0:  // 返回主菜单
                    break;
                default:
                    printf("无效的选择，请重新输入！\n");
                    continue;
                }
                if (subChoice == 0) {
                    break;
                }
            }
            break;

        case 5:  // 删除评论
            printf("请输入要删除的评论ID：");
            status = readInt(NULL, &commentId);
            if (status == 0) {
                goto cleanup;
            }
            if (status < 0) {
                printf("无效的评论ID！\n");
                break;
            }
            deleteCommentFromSystem(&system, commentId);
            break;

        case 6:  // 点赞评论
            printf("请输入要点赞的评论ID：");
            status = readInt(NULL, &commentId);
            if (status == 0) {
                goto cleanup;
            }
            if (status < 0) {
                printf("无效的评论ID！\n");
                break;
            }
            {
                CommentNode* target = findCommentInSystem(&system, commentId);
                if (target != NULL) {
                    likeComment(target);
                } else {
                    printf("未找到ID为 %d 的评论！\n", commentId);
                }
            }
            break;

        case 7:  // 统计信息
            {
                int total = countTotalComments(&system);
                int maxDepth = getSystemMaxDepth(&system);
                printf("\n========== 统计信息 ==========\n");
                printf("主评论数量：%d\n", system.rootCount);
                printf("总评论数量：%d\n", total);
                printf("最大嵌套层数：%d（最大回复深度：%d）\n",
                       maxDepth, maxDepth > 0 ? maxDepth - 1 : 0);
                if (system.rootCount > 0) {
                    printf("平均每主评论回复数：%.2f\n",
                           (float)(total - system.rootCount) / system.rootCount);
                } else {
                    printf("平均每主评论回复数：0.00\n");
                }
                printf("==============================\n\n");
            }
            break;

        case 0:  // 退出程序
            printf("感谢使用，再见！\n");
            goto cleanup;

        default:
            printf("无效的选择，请重新输入！\n");
            break;
        }
    }

cleanup:
    // 释放所有动态分配的内存（级联删除每棵评论树，再释放森林数组）
    for (i = 0; i < system.rootCount; i++) {
        deleteComment(system.rootComments[i]);
    }
    if (system.rootComments != NULL) {
        free(system.rootComments);
        system.rootComments = NULL;
    }
    system.rootCount = 0;
    system.rootCapacity = 0;
    return 0;
}
