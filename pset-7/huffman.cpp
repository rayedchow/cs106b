/*
 * Rayed Chowdhury and Jun Jang
 * CS106B, Assignment 7
 */
#include "bits.h"
#include "treenode.h"
#include "huffman.h"
#include "map.h"
#include "vector.h"
#include "priorityqueue.h"
#include "SimpleTest.h"
using namespace std;

/*
 * Parameters: tree is the encoding tree; messageBits holds the encoded message
 * Returns: decoded text; consumes messageBits and leaves tree unchanged
 * Preconditions: tree is nonempty and well-formed; messageBits is a valid encoding
 */
string decodeText(EncodingTreeNode* tree, Queue<Bit>& messageBits) {
    string text;
    while (!messageBits.isEmpty()) {
        EncodingTreeNode* current = tree;
        while (!current->isLeaf()) {
            if (messageBits.dequeue() == 0) {
                current = current->zero;
            } else {
                current = current->one;
            }
        }
        text += current->getChar();
    }
    return text;
}

/*
 * Parameters: treeShape holds preorder node bits; treeLeaves holds leaf characters
 * Returns: a newly allocated tree; consumes its shape bits and leaf characters
 * Preconditions: the queues describe a valid encoding tree
 */
EncodingTreeNode* unflattenTree(Queue<Bit>& treeShape, Queue<char>& treeLeaves) {
    if (treeShape.dequeue() == 0) {
        return new EncodingTreeNode(treeLeaves.dequeue());
    }
    EncodingTreeNode* zero = unflattenTree(treeShape, treeLeaves);
    EncodingTreeNode* one = unflattenTree(treeShape, treeLeaves);
    return new EncodingTreeNode(zero, one);
}

/*
 * Parameters: data holds a flattened tree and the encoded message bits
 * Returns: original text; consumes data's queues
 * Preconditions: data was produced by a correct compress operation
 */
string decompress(EncodedData& data) {
    EncodingTreeNode* tree = unflattenTree(data.treeShape, data.treeLeaves);
    string text = decodeText(tree, data.messageBits);
    deallocateTree(tree);
    return text;
}

/*
 * Parameters: text is the input whose character frequencies determine the tree
 * Returns: a newly allocated optimal Huffman tree
 * Errors: text has fewer than two distinct characters
 */
EncodingTreeNode* buildHuffmanTree(string text) {
    Map<char, int> frequencies;
    for (char ch : text) {
        frequencies[ch]++;
    }
    if (frequencies.size() < 2) {
        error("Huffman encoding needs at least two distinct characters.");
    }
    PriorityQueue<EncodingTreeNode*> forest;
    for (char ch : frequencies) {
        forest.enqueue(new EncodingTreeNode(ch), frequencies[ch]);
    }
    while (forest.size() > 1) {
        double weight = forest.peekPriority();
        EncodingTreeNode* zero = forest.dequeue();
        weight += forest.peekPriority();
        EncodingTreeNode* one = forest.dequeue();
        forest.enqueue(new EncodingTreeNode(zero, one), weight);
    }
    return forest.dequeue();
}

/*
 * Parameters: tree is the current subtree; trail holds its root-to-node bits
 *             codebook receives each character's bit sequence
 * Preconditions: tree is nonempty and well-formed
 * maps each leaf's trail of bits, restoring the trail before returning
 */
void buildEncodingMap(EncodingTreeNode* tree, Vector<Bit>& trail,
                      Map<char, Vector<Bit>>& codebook) {
    if (tree->isLeaf()) {
        codebook[tree->getChar()] = trail;
        return;
    }
    trail.add(0);
    buildEncodingMap(tree->zero, trail, codebook);
    trail.remove(trail.size() - 1);

    trail.add(1);
    buildEncodingMap(tree->one, trail, codebook);
    trail.remove(trail.size() - 1);
}

/*
 * Parameters: tree is the encoding tree; text is the message to encode
 * Returns: encoded bits, leaving tree unchanged
 * Preconditions: tree is nonempty and has a code for every character in text
 */
Queue<Bit> encodeText(EncodingTreeNode* tree, string text) {
    Map<char, Vector<Bit>> codebook;
    Vector<Bit> trail;
    buildEncodingMap(tree, trail, codebook);
    Queue<Bit> result;
    for (char ch : text) {
        for (Bit bit : codebook[ch]) {
            result.enqueue(bit);
        }
    }
    return result;
}

/*
 * Parameters: tree is the tree to flatten; treeShape and treeLeaves receive its data
 * Preconditions: tree is nonempty and well-formed; both queues start empty
 * writes preorder shape bits and left-to-right leaf characters without changing tree
 */
void flattenTree(EncodingTreeNode* tree, Queue<Bit>& treeShape, Queue<char>& treeLeaves) {
    treeShape.enqueue(tree->isLeaf() ? 0 : 1);
    if (tree->isLeaf()) {
        treeLeaves.enqueue(tree->getChar());
    } else {
        flattenTree(tree->zero, treeShape, treeLeaves);
        flattenTree(tree->one, treeShape, treeLeaves);
    }
}

/*
 * Parameters: messageText is the input to compress
 * Returns: flattened encoding tree and encoded message bits
 * Errors: messageText has fewer than two distinct characters
 */
EncodedData compress(string messageText) {
    EncodingTreeNode* tree = buildHuffmanTree(messageText);
    EncodedData data;
    flattenTree(tree, data.treeShape, data.treeLeaves);
    data.messageBits = encodeText(tree, messageText);
    deallocateTree(tree);
    return data;
}

/* * * * * * Testing Helper Functions Below This Point * * * * * */

/*
 * Parameters: none
 * Returns: a new T-R-S-E example tree with codes T=0, R=100, S=101, E=11
 */
EncodingTreeNode* createExampleTree() {
    EncodingTreeNode* rsBranch = new EncodingTreeNode(new EncodingTreeNode('R'),
                                                      new EncodingTreeNode('S'));
    EncodingTreeNode* rightBranch = new EncodingTreeNode(rsBranch, new EncodingTreeNode('E'));
    return new EncodingTreeNode(new EncodingTreeNode('T'), rightBranch);
}

/*
 * Parameters: t is the tree to free, or nullptr
 * Preconditions: nodes belong only to this tree and were allocated with new
 * frees all nodes after freeing their children
 */
void deallocateTree(EncodingTreeNode* t) {
    if (t != nullptr) {
        deallocateTree(t->zero);
        deallocateTree(t->one);
        delete t;
    }
}

/*
 * Parameters: a and b are the trees to compare, possibly nullptr
 * Returns: true if their shapes and leaf characters match
 * compares no character values in interior nodes
 */
bool areEqual(EncodingTreeNode* a, EncodingTreeNode* b) {
    if (a == nullptr || b == nullptr) {
        return a == b;
    }
    if (a->isLeaf() || b->isLeaf()) {
        return a->isLeaf() && b->isLeaf() && a->getChar() == b->getChar();
    }
    return areEqual(a->zero, b->zero) && areEqual(a->one, b->one);
}

/* * * * * * Test Cases Below This Point * * * * * */

STUDENT_TEST("Example tree has the required shape and can be freed") {
    EncodingTreeNode* tree = createExampleTree();
    EXPECT_EQUAL(tree->zero->getChar(), 'T');
    EXPECT_EQUAL(tree->one->zero->zero->getChar(), 'R');
    EXPECT_EQUAL(tree->one->zero->one->getChar(), 'S');
    EXPECT_EQUAL(tree->one->one->getChar(), 'E');
    deallocateTree(tree);
    deallocateTree(nullptr);
}

STUDENT_TEST("Tree equality handles empty, different, swapped, and copied trees") {
    EXPECT(areEqual(nullptr, nullptr));
    EncodingTreeNode* simple = new EncodingTreeNode(new EncodingTreeNode('A'),
                                                   new EncodingTreeNode('B'));
    EncodingTreeNode* copy = new EncodingTreeNode(new EncodingTreeNode('A'),
                                                 new EncodingTreeNode('B'));
    EXPECT(!areEqual(simple, nullptr));
    EXPECT(!areEqual(nullptr, simple));
    EXPECT(areEqual(simple, copy));
    // Interior characters are unused and should not affect equality.
    simple->ch = 'x';
    copy->ch = 'y';
    EXPECT(areEqual(simple, copy));
    copy->zero->ch = 'B';
    copy->one->ch = 'A';
    EXPECT(!areEqual(simple, copy));
    copy->zero->ch = 'A';
    copy->one->ch = 'C';
    EXPECT(!areEqual(simple, copy));
    EncodingTreeNode* example = createExampleTree();
    EncodingTreeNode* exampleCopy = createExampleTree();
    EXPECT(!areEqual(example, simple));
    EXPECT(areEqual(example, exampleCopy));
    EXPECT(!areEqual(example, example->one));
    EXPECT(!areEqual(example->zero, example));
    deallocateTree(simple);
    deallocateTree(copy);
    deallocateTree(example);
    deallocateTree(exampleCopy);
}

STUDENT_TEST("Decode empty and repeated messages with a two-leaf tree") {
    EncodingTreeNode* tree = new EncodingTreeNode(new EncodingTreeNode('A'),
                                                 new EncodingTreeNode('B'));
    Queue<Bit> bits;
    EXPECT_EQUAL(decodeText(tree, bits), "");
    bits = {0, 1, 1, 0};
    EXPECT_EQUAL(decodeText(tree, bits), "ABBA");
    EXPECT_EQUAL(tree->zero->getChar(), 'A');
    deallocateTree(tree);
}

STUDENT_TEST("Unflatten the FLERA warmup tree and a single leaf") {
    Queue<Bit> shape = {1, 1, 0, 1, 0, 0, 1, 0, 0};
    Queue<char> leaves = {'F', 'L', 'E', 'R', 'A'};
    EncodingTreeNode* tree = unflattenTree(shape, leaves);
    EXPECT_EQUAL(tree->zero->zero->getChar(), 'F');
    EXPECT_EQUAL(tree->zero->one->zero->getChar(), 'L');
    EXPECT_EQUAL(tree->zero->one->one->getChar(), 'E');
    EXPECT_EQUAL(tree->one->zero->getChar(), 'R');
    EXPECT_EQUAL(tree->one->one->getChar(), 'A');
    deallocateTree(tree);
    shape = {0};
    leaves = {'Z'};
    tree = unflattenTree(shape, leaves);
    EXPECT(tree->isLeaf());
    EXPECT_EQUAL(tree->getChar(), 'Z');
    deallocateTree(tree);
}

STUDENT_TEST("Flatten and unflatten preserve the tree") {
    EncodingTreeNode* tree = createExampleTree();
    Queue<Bit> shape;
    Queue<char> leaves;
    flattenTree(tree, shape, leaves);
    EncodingTreeNode* restored = unflattenTree(shape, leaves);
    EXPECT(areEqual(tree, restored));
    deallocateTree(tree);
    deallocateTree(restored);
}

STUDENT_TEST("Encode empty text and repeat one character using a two-leaf tree") {
    EncodingTreeNode* tree = new EncodingTreeNode(new EncodingTreeNode('A'),
                                                 new EncodingTreeNode('B'));
    EXPECT(encodeText(tree, "").isEmpty());
    Queue<Bit> expected = {0, 0, 0, 0};
    EXPECT_EQUAL(encodeText(tree, "AAAA"), expected);
    Queue<Bit> bits = encodeText(tree, "ABBAAB");
    EXPECT_EQUAL(decodeText(tree, bits), "ABBAAB");
    deallocateTree(tree);
}

STUDENT_TEST("Huffman building and compression reject fewer than two characters") {
    EXPECT_ERROR(buildHuffmanTree(""));
    EXPECT_ERROR(buildHuffmanTree("AAAA"));
    EXPECT_ERROR(compress(""));
    EXPECT_ERROR(compress("Z"));
}

STUDENT_TEST("Two-character and tied-frequency inputs have optimal encoding lengths") {
    EncodingTreeNode* tree = buildHuffmanTree("AAAAAB");
    EXPECT_EQUAL(encodeText(tree, "AAAAAB").size(), 6);
    deallocateTree(tree);
    tree = buildHuffmanTree("ABCD");
    EXPECT_EQUAL(encodeText(tree, "ABCD").size(), 8);
    deallocateTree(tree);
    tree = buildHuffmanTree("BOOKKEEPER");
    EXPECT_EQUAL(encodeText(tree, "BOOKKEEPER").size(), 25);
    deallocateTree(tree);
}

STUDENT_TEST("Compression handles every byte, null characters, and long inputs") {
    string binary;
    for (int i = 0; i < 256; i++) {
        binary += char(i);
    }
    EncodedData data = compress(binary);
    EXPECT_EQUAL(data.messageBits.size(), 256 * 8);
    EXPECT_EQUAL(decompress(data), binary);
    string longText(100000, 'A');
    longText += string(1000, 'B');
    data = compress(longText);
    EXPECT_EQUAL(decompress(data), longText);
}

STUDENT_TEST("Warmup codes decode MOONS and encode SONS") {
    Queue<Bit> shape = {1, 1, 0, 1, 0, 0, 0};
    Queue<char> leaves = {'N', 'M', 'S', 'O'};
    EncodingTreeNode* tree = unflattenTree(shape, leaves);
    Queue<Bit> bits = {0, 1, 0, 1, 1, 0, 0, 0, 1, 1};
    EXPECT_EQUAL(decodeText(tree, bits), "MOONS");
    Queue<Bit> expected = {0, 1, 1, 1, 0, 0, 0, 1, 1};
    EXPECT_EQUAL(encodeText(tree, "SONS"), expected);
    flattenTree(tree, shape, leaves);
    EXPECT_EQUAL(shape, (Queue<Bit>{1, 1, 0, 1, 0, 0, 0}));
    EXPECT_EQUAL(leaves, (Queue<char>{'N', 'M', 'S', 'O'}));
    deallocateTree(tree);
}

/* * * * * Provided Tests Below This Point * * * * */

PROVIDED_TEST("decodeText, small example encoding tree") {
    EncodingTreeNode* tree = createExampleTree(); // see diagram above
    EXPECT(tree != nullptr);

    Queue<Bit> messageBits = { 1, 1 }; // E
    EXPECT_EQUAL(decodeText(tree, messageBits), "E");

    messageBits = { 1, 0, 1, 1, 1, 0 }; // SET
    EXPECT_EQUAL(decodeText(tree, messageBits), "SET");

    messageBits = { 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1}; // STREETS
    EXPECT_EQUAL(decodeText(tree, messageBits), "STREETS");

    deallocateTree(tree);
}

PROVIDED_TEST("unflattenTree, small example encoding tree") {
    EncodingTreeNode* reference = createExampleTree(); // see diagram above
    Queue<Bit>  treeShape  = { 1, 0, 1, 1, 0, 0, 0 };
    Queue<char> treeLeaves = { 'T', 'R', 'S', 'E' };
    EncodingTreeNode* tree = unflattenTree(treeShape, treeLeaves);

    EXPECT(areEqual(tree, reference));

    deallocateTree(tree);
    deallocateTree(reference);
}

PROVIDED_TEST("decompress, small example input") {
    EncodedData data = {
        { 1, 0, 1, 1, 0, 0, 0 }, // treeShape
        { 'T', 'R', 'S', 'E' },  // treeLeaves
        { 0, 1, 0, 0, 1, 1, 1, 0, 1, 1, 0, 1 } // messageBits
    };

    EXPECT_EQUAL(decompress(data), "TRESS");
}

PROVIDED_TEST("buildHuffmanTree, small example encoding tree") {
    EncodingTreeNode* reference = createExampleTree(); // see diagram above
    EncodingTreeNode* tree = buildHuffmanTree("STREETTEST");
    EXPECT(areEqual(tree, reference));

    deallocateTree(reference);
    deallocateTree(tree);
}

PROVIDED_TEST("encodeText, small example encoding tree") {
    EncodingTreeNode* reference = createExampleTree(); // see diagram above

    Queue<Bit> messageBits = { 1, 1 }; // E
    EXPECT_EQUAL(encodeText(reference, "E"), messageBits);

    messageBits = { 1, 0, 1, 1, 1, 0 }; // SET
    EXPECT_EQUAL(encodeText(reference, "SET"), messageBits);

    messageBits = { 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1 }; // STREETS
    EXPECT_EQUAL(encodeText(reference, "STREETS"), messageBits);

    deallocateTree(reference);
}

PROVIDED_TEST("flattenTree, small example encoding tree") {
    EncodingTreeNode* reference = createExampleTree(); // see diagram above
    Queue<Bit>  expectedShape  = { 1, 0, 1, 1, 0, 0, 0 };
    Queue<char> expectedLeaves = { 'T', 'R', 'S', 'E' };

    Queue<Bit>  treeShape;
    Queue<char> treeLeaves;
    flattenTree(reference, treeShape, treeLeaves);

    EXPECT_EQUAL(treeShape,  expectedShape);
    EXPECT_EQUAL(treeLeaves, expectedLeaves);

    deallocateTree(reference);
}

PROVIDED_TEST("compress, small example input") {
    EncodedData data = compress("STREETTEST");
    Queue<Bit>  treeShape   = { 1, 0, 1, 1, 0, 0, 0 };
    Queue<char> treeChars   = { 'T', 'R', 'S', 'E' };
    Queue<Bit>  messageBits = { 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0, 0, 1, 1, 1, 0, 1, 0 };

    EXPECT_EQUAL(data.treeShape, treeShape);
    EXPECT_EQUAL(data.treeLeaves, treeChars);
    EXPECT_EQUAL(data.messageBits, messageBits);
}

PROVIDED_TEST("Test end-to-end compress -> decompress") {
    Vector<string> inputs = {
        "HAPPY HIP HOP",
        "Nana Nana Nana Nana Nana Nana Nana Nana Batman",
        "Research is formalized curiosity. It is poking and prying with a purpose. – Zora Neale Hurston",
    };

    for (string input: inputs) {
        EncodedData data = compress(input);
        string output = decompress(data);

        EXPECT_EQUAL(input, output);
    }
}
