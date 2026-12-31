# 模拟抖音评论系统（C 语言多叉树实现）

依据《模拟抖音评论系统实现》文档，使用多叉树（N-ary Tree）与动态数组实现的简易评论系统。每条主评论是一棵树的根节点，整个系统是一棵森林；回复作为子节点，支持任意多个回复、层级缩进显示与级联删除。

## 目录结构

```
.
├── comments/
│   └── comment_system.c   # 完整实现（按文档十个阶段编写）
├── tests/
│   └── smoke_input.txt    # 冒烟测试输入（覆盖文档测试清单）
└── README.md
```

## 数据结构

```c
typedef struct CommentNode {
    int id;                        // 评论ID（自动递增、唯一）
    char content[MAX_CONTENT_LEN]; // 评论内容
    char author[MAX_AUTHOR_LEN];   // 作者名称
    time_t timestamp;              // 时间戳
    int likeCount;                 // 点赞数
    struct CommentNode* parent;    // 父节点（NULL 表示主评论）
    struct CommentNode** children; // 子节点动态数组
    int childCount;                // 当前子节点数量
    int childCapacity;             // 数组容量（realloc 动态扩容）
    int depth;                     // 嵌套深度（0 表示主评论）
} CommentNode;
```

- `CommentSystem` 以动态数组管理所有主评论（森林），`nextId` 自动生成唯一 ID。
- `MAX_DEPTH = 3`：主评论 depth=0，最多支持 3 层回复（depth=1/2/3），第 4 层回复会被拒绝。
- 常量：`MAX_CONTENT_LEN 512`、`MAX_AUTHOR_LEN 64`、`INIT_CHILDREN_CAPACITY 4`。

## 功能菜单

| 主菜单 | 功能 |
| --- | --- |
| 1. 添加主评论 | 输入内容与作者，创建一棵新评论树 |
| 2. 添加回复 | 输入父评论 ID、内容与作者，建立父子关系并校验深度限制 |
| 3. 显示所有评论 | 前序遍历，按层级缩进输出 `[作者] 内容 (点赞/ID/层级/时间)` |
| 4. 查找评论 | 子菜单：1. 根据 ID 查找；2. 根据作者查找；0. 返回主菜单 |
| 5. 删除评论 | 输入 ID，级联删除该评论及其所有回复（后序遍历） |
| 6. 点赞评论 | 输入 ID，增加点赞数 |
| 7. 统计信息 | 主评论数、总评论数、最大嵌套层数、平均每主评论回复数 |
| 0. 退出程序 | 释放全部动态内存后退出 |

完整函数清单见源码：`createCommentNode`、`addReply`、`initCommentSystem`、`addRootComment`、`displayComment`、`postOrderTraverse`、`displayAllComments`、`findCommentById`、`findCommentInSystem`、`findCommentsByAuthor`、`removeFromParent`、`deleteComment`、`deleteCommentFromSystem`、`countAllComments`、`countTotalComments`、`getTreeDepth`、`likeComment`、`inputCommentInfo`、`showMainMenu`、`showSearchMenu`。

## 编译与运行

```bash
cd comments
gcc comment_system.c -o comment_system
./comment_system
```

Windows 控制台若中文乱码，可使用 `-fexec-charset=GBK` 编译；MSVC 可用：

```bat
cl /utf-8 /W3 comment_system.c
comment_system.exe
```

### 冒烟测试

```bash
./comments/comment_system.exe < tests/smoke_input.txt
```

覆盖：空系统操作、添加主评论与 1~3 层回复、拒绝第 4 层回复、树形显示、按 ID/作者查找、点赞、级联删除（叶子/含子节点/主评论）、统计信息、非法输入与 EOF 退出。

## Git 提交

```bash
git add .
git commit -m "comments"
git push origin master
```
