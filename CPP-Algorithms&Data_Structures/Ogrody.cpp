/*

    This program implements a segment tree with lazy propagation to 
    maintain lengths of non-decreasing sequences in an array:
    - Each node stores:
        * leftLen – length of non-decreasing sequence starting at left end
        * rightLen – length ending at right end
        * maxLen – maximum length inside interval
        * lazy – for deferred updates
        * leftVal and rightVal – values at the ends
    - Supports two operations efficiently:
        * N a b k – increment all elements in interval [a, b] by k
        * C a b – query the maximum non-decreasing subsequence length in [a, b]
    - Uses lazy propagation to defer updates and merge function to combine child nodes.
    - Handles queries and updates in O(log n) per operation.

*/

#include <iostream>
#include <vector>
#include <algorithm>
using namespace std;

// Segment Tree with lazy propagation
struct Node {
    // Lengths of non-decreasing sequences:
    int leftLen;  // starts at the beginning of the left interval
    int rightLen; // ends at the end of the right interval
    int maxLen;   // maximum length in this interval

    int lazy;     // For lazy propagation

    // Values at the left and right ends of this interval
    int leftVal, rightVal;
    int l, r;     // [l, r]

    Node() : leftLen(0), rightLen(0), maxLen(0), lazy(0), leftVal(0), rightVal(0), l(0), r(0) {}
    Node(int l, int r) : leftLen(1), rightLen(1), maxLen(1), lazy(0), leftVal(0), rightVal(0), l(l), r(r) {}
};

// n and the segment tree
int n;
vector<Node> tree(2000000);

Node merge(const Node &left, const Node &right) {
    Node res;
    
    res.leftVal = left.leftVal;
    res.rightVal = right.rightVal;
    res.l = left.l; res.r = right.r;

    res.leftLen = left.leftLen;
    if (left.leftLen == left.r - left.l + 1 && left.rightVal <= right.leftVal) {
        res.leftLen += right.leftLen;
    }

    res.rightLen = right.rightLen;
    if (right.rightLen == right.r - right.l + 1 && left.rightVal <= right.leftVal) {
        res.rightLen += left.rightLen;
    }

    res.maxLen = max({left.maxLen, right.maxLen, (left.rightVal <= right.leftVal ? left.rightLen + right.leftLen : 0)});

    return res;
}

void push(int v) {
    if (tree[v].lazy != 0) {
        tree[v].leftVal += tree[v].lazy;
        tree[v].rightVal += tree[v].lazy;

        // Update children if not a leaf.
        if (tree[v].l != tree[v].r) {
            tree[v * 2 + 1].lazy += tree[v].lazy;
            tree[v * 2].lazy += tree[v].lazy;
        } 

        tree[v].lazy = 0;
    }
}

void build(int v, int l, int r) {
    if (l == r) { // leaf node
        tree[v] = Node(l, r);
    } else {
        int mid = (l + r) / 2;
        build(2 * v, l, mid);
        build(2 * v + 1, mid + 1, r);
        tree[v] = merge(tree[v * 2], tree[v * 2 + 1]);
    }
}

void update(int v, int a, int b, int k) {
    // Apply pending updates
    push(v);
    
    if (a <= b) {
        // If the current node exactly matches [a, b], update lazy
        if (tree[v].l == a && tree[v].r == b) {
            tree[v].lazy = k;
            push(v);
        } else {
            update(v * 2, a, min(b, tree[2 * v].r), k);
            update(v * 2 + 1, max(tree[v * 2 + 1].l, a), b, k);
            
            tree[v] = merge(tree[v * 2], tree[v * 2 + 1]);
        }
    }
}

Node query(int v, int a, int b) {
    // Apply pending updates
    push(v);

    // If current node exactly matches [a, b], return it
    if (tree[v].l == a && tree[v].r == b) {
        return tree[v];
    } 

    if (b <= tree[v * 2].r) return query(v * 2, a, b); // go left
    if (a > tree[v * 2].r) return query(v * 2 + 1, a, b); // go right

    // Interval spans both children
    Node left = query(v * 2, a, tree[v * 2].r);
    Node right = query(v * 2 + 1, tree[v * 2 + 1].l, b);

    return merge(left, right);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int m;
    cin >> n >> m;

    // Build segment tree
    build(1, 1, n);

    for (int i = 0; i < m; ++i) {
        char type;
        cin >> type;

        if (type == 'N') {
            int a, b, k;
            cin >> a >> b >> k;
            update(1, a, b, k);
        } else if (type == 'C') {
            int a, b;
            cin >> a >> b;
            Node res = query(1, a, b);
            cout << res.maxLen << '\n';
        }
    }

    return 0;
}