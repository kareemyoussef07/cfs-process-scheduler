    //janahassan
}
struct Node {
    Process* p;
    Node* l, * r, * par;
    bool red;
};

class RBTree {
public:
    Node* NIL;       // sentinel (always black)
    Node* root;
    Node* leftmost;  // cached minimum -> O(1) getMin
    int sz = 0;

    RBTree() {
        NIL = new Node{ nullptr, nullptr, nullptr, nullptr, false };
        NIL->l = NIL->r = NIL->par = NIL;
        root = leftmost = NIL;
    }
    ~RBTree() { destroy(root); delete NIL; }

    // order by vruntime, tie-break by pid
    static bool less(const Process* a, const Process* b) {
        if (a->vruntime != b->vruntime) return a->vruntime < b->vruntime;
        return a->pid < b->pid;
    }

    bool empty() const { return sz == 0; }
    Process* getMin() const { return leftmost == NIL ? nullptr : leftmost->p; }

    Node* insert(Process* p) {
        Node* z = new Node{ p, NIL, NIL, NIL, true };
        Node* y = NIL, * x = root;
        while (x != NIL) {
            y = x;
            x = less(p, x->p) ? x->l : x->r;
        }
        z->par = y;
        if (y == NIL) root = z;
        else if (less(p, y->p)) y->l = z;
        else y->r = z;
        if (leftmost == NIL || less(p, leftmost->p)) leftmost = z;
        insertFixup(z);
        sz++;
        return z;
    }
void rotateLeft(Node* x) {
    Node* y = x->r;
    x->r = y->l;
    if (y->l != NIL) y->l->par = x;
    y->par = x->par;
    if (x->par == NIL) root = y;
    else if (x == x->par->l) x->par->l = y;
    else x->par->r = y;
    y->l = x;
    x->par = y;
}
void rotateRight(Node* x) {
    Node* y = x->l;
    x->l = y->r;
    if (y->r != NIL) y->r->par = x;
    y->par = x->par;
    if (x->par == NIL) root = y;
    else if (x == x->par->r) x->par->r = y;
    else x->par->l = y;
    y->r = x;
    x->par = y;
}
void insertFixup(Node* z) {
    while (z->par->red) {
        if (z->par == z->par->par->l) {
            Node* y = z->par->par->r;  // uncle
            if (y->red) {
                z->par->red = false;
                y->red = false;
                z->par->par->red = true;
                z = z->par->par;
            }
            else {
                if (z == z->par->r) { z = z->par; rotateLeft(z); }
                z->par->red = false;
                z->par->par->red = true;
                rotateRight(z->par->par);
            }
        }
        else {
            Node* y = z->par->par->l;
            if (y->red) {
                z->par->red = false;
                y->red = false;
                z->par->par->red = true;
                z = z->par->par;
            }
            else {
                if (z == z->par->l) { z = z->par; rotateRight(z); }
                z->par->red = false;
                z->par->par->red = true;
                rotateLeft(z->par->par);
            }
        }
    }
    root->red = false;
}
