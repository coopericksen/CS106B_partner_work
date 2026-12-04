/* huffman.cpp
 * Cooper Ericksen & Odelia Kislyuk
 * 2026-12-02
 */

#include "bits.h"
#include "treenode.h"
#include "huffman.h"
#include "map.h"
#include "vector.h"
#include "priorityqueue.h"
#include "strlib.h"
#include "SimpleTest.h"  // IWYU pragma: keep (needed to quiet spurious warning)
using namespace std;

/**
 * Given a Queue<Bit> containing the compressed message bits and the encoding tree
 * used to encode those bits, decode the bits back to the original message text.
 *
 * You can assume that tree is a well-formed non-empty encoding tree and
 * messageBits queue contains a valid sequence of encoded bits.
 *
 * Your implementation may change the messageBits queue however you like. There
 * are no requirements about what it should look like after this function
 * returns. The encoding tree should be unchanged.
 *
 * Loops through the message, traversing the tree based on each bit it encounters.
 * Upon reaching a leaf, it adds the associated character to a result string and moves
 * the current pointer back to the start of the tree.
 */
string decodeText(EncodingTreeNode* tree, Queue<Bit>& messageBits) {
    EncodingTreeNode* current = tree;
    string result = "";

    while (messageBits.size() > 0) {
        Bit currentBit = messageBits.dequeue();

        if (currentBit == 0) {
            current = current->zero;
        } else {
            current = current->one;
        }

        if (current->isLeaf()) {
            result += current->getChar();
            current = tree;
        }
    }

    return result;
}

/**
 * Reconstruct encoding tree from flattened form Queue<Bit> and Queue<char>.
 *
 * You can assume that the queues are well-formed and represent
 * a valid encoding tree.
 *
 * Your implementation may change the queue parameters however you like. There
 * are no requirements about what they should look like after this function
 * returns.
 *
 * Recursively loops through the treeShape queue to build the structure of the tree.
 * Base case is finding a leaf and returning the current node as a leaf with the next
 * char in the treeLeaves queue.
 */
EncodingTreeNode* unflattenTree(Queue<Bit>& treeShape, Queue<char>& treeLeaves) {
    Bit currentBit = treeShape.dequeue();
    EncodingTreeNode* tree;

    if (currentBit == 0) {
        char leaf = treeLeaves.dequeue();
        tree = new EncodingTreeNode(leaf);
    } else {
        EncodingTreeNode* zero = unflattenTree(treeShape, treeLeaves);
        EncodingTreeNode* one = unflattenTree(treeShape, treeLeaves);
        tree = new EncodingTreeNode(zero, one);
    }

    return tree;
}

/**
 * Decompress the given EncodedData and return the original text.
 *
 * You can assume the input data is well-formed and was created by a correct
 * implementation of compress.
 *
 * Your implementation may change the data parameter however you like. There
 * are no requirements about what it should look like after this function
 * returns.
 *
 * Splits the data object into its three components and use them to build
 * a tree and decode the text using our other functions. The tree is then
 * deallocated and the decoded message is returned.
 */
string decompress(EncodedData& data) {
    Queue<Bit> treeShape = data.treeShape;
    Queue<char> treeLeaves = data.treeLeaves;
    Queue<Bit> messageBits = data.messageBits;
    
    EncodingTreeNode* tree = unflattenTree(treeShape, treeLeaves);

    string message = decodeText(tree, messageBits);

    deallocateTree(tree);
    tree = nullptr;

    return message;
}

/* Helper function for frequency analysis of text to build huffman tree
 */
Map<char, int> createFrequencyMap(string text) {
    Map<char, int> frequencyMap;

    for (char letter: text) {
        frequencyMap[letter]++;
    }

    return frequencyMap;
}

/**
 * Constructs an optimal Huffman coding tree for the given text, using
 * the algorithm described in lecture.
 *
 * Reports an error if the input text does not contain at least
 * two distinct characters.
 *
 * When assembling larger trees out of smaller ones, make sure to set the first
 * tree dequeued from the queue to be the zero subtree of the new tree and the
 * second tree as the one subtree.
 *
 */
EncodingTreeNode* buildHuffmanTree(string text) {

    Map<char, int> frequencyMap = createFrequencyMap(text);

    if (frequencyMap.size() < 2) {
        error("Not enough unique characters in input");
    }

    PriorityQueue<EncodingTreeNode*> pq;
    for (char letter: frequencyMap) {
        pq.enqueue(new EncodingTreeNode(letter), frequencyMap[letter]);
    }

    while (pq.size() > 1) {
        double zeroPriority = pq.peekPriority();
        EncodingTreeNode* zero = pq.dequeue();

        double onePriority = pq.peekPriority();
        EncodingTreeNode* one = pq.dequeue();

        pq.enqueue(new EncodingTreeNode(zero, one), zeroPriority + onePriority);
    }

    return pq.dequeue();
}

/* Helper function to build a map of each characters bit sequence for the given tree.
 */
void buildTreeMap(EncodingTreeNode* tree, Vector<Bit> sequence, Map<char, Vector<Bit>>& treeMap) {
    Bit zero = 0;
    Bit one = 1;

    if (tree->isLeaf()) {
        treeMap[tree->getChar()] = sequence;
        return;
    }

    buildTreeMap(tree->zero, sequence + zero, treeMap);
    buildTreeMap(tree->one, sequence + one, treeMap);
}
Map<char, Vector<Bit>> buildTreeMap(EncodingTreeNode* tree) {
    Map<char, Vector<Bit>> treeMap;
    Vector<Bit> sequence;
    buildTreeMap(tree, sequence, treeMap);
    return treeMap;
}

/**
 * Given a string and an encoding tree, encode the text using the tree
 * and return a Queue<Bit> of the encoded bit sequence.
 *
 * You can assume tree is a valid non-empty encoding tree and contains an
 * encoding for every character in the text.
 *
 * Maps out the tree using our helper function buildTreeMap. The treeMap
 * is then used to encode each letter in sequence and add them to the queue.
 */
Queue<Bit> encodeText(EncodingTreeNode* tree, string text) {
    Queue<Bit> encodedText;

    Map<char, Vector<Bit>> treeMap = buildTreeMap(tree);

    for (char character: text) {
        Vector<Bit> charSequence = treeMap[character];
        for (Bit value: charSequence) {
            encodedText.enqueue(value);
        }
    }

    return encodedText;
}

/**
 * Flatten the given tree into a Queue<Bit> and Queue<char> in the manner
 * specified in the assignment writeup.
 *
 * You can assume the input queues are empty on entry to this function.
 *
 * You can assume tree is a valid well-formed encoding tree.
 *
 * Recursive approach to add bits to the treeShape queue and to add chars
 * to the treeLeaves queue.
 */
void flattenTree(EncodingTreeNode* tree, Queue<Bit>& treeShape, Queue<char>& treeLeaves) {
    Bit zero = 0;
    Bit one = 1;

    if (tree->isLeaf()) {
        treeShape.enqueue(zero);
        treeLeaves.enqueue(tree->getChar());
        return;
    }

    treeShape.enqueue(one);
    flattenTree(tree->zero, treeShape, treeLeaves);
    flattenTree(tree->one, treeShape, treeLeaves);
}

/**
 * Compress the input text using Huffman coding, producing as output
 * an EncodedData containing the encoded message and flattened
 * encoding tree used.
 *
 * Reports an error if the message text does not contain at least
 * two distinct characters.
 *
 */
EncodedData compress(string messageText) {
    EncodingTreeNode* tree = buildHuffmanTree(messageText);

    Queue<Bit> messageBits = encodeText(tree, messageText);

    Queue<Bit> treeShape;
    Queue<char> treeLeaves;
    flattenTree(tree, treeShape, treeLeaves);

    EncodedData compressed;
    compressed.messageBits = messageBits;
    compressed.treeShape = treeShape;
    compressed.treeLeaves = treeLeaves;

    deallocateTree(tree);
    tree = nullptr;

    return compressed;
}

/* * * * * * Testing Helper Functions Below This Point * * * * * */

EncodingTreeNode* createExampleTree() {
    /* Example encoding tree used in multiple test cases:
     *                *
     *              /   \
     *             T     *
     *                  / \
     *                 *   E
     *                / \
     *               R   S
     */

    EncodingTreeNode* leafT = new EncodingTreeNode('T');
    EncodingTreeNode* leafR = new EncodingTreeNode('R');
    EncodingTreeNode* leafS = new EncodingTreeNode('S');
    EncodingTreeNode* leafE = new EncodingTreeNode('E');

    EncodingTreeNode* tree = new EncodingTreeNode(leafT, new EncodingTreeNode(new EncodingTreeNode(leafR, leafS), leafE));

    return tree;
}

void deallocateTree(EncodingTreeNode* t) {
    if (t == nullptr) return;
    deallocateTree(t->zero);
    deallocateTree(t->one);
    delete t;
}

bool areEqual(EncodingTreeNode* a, EncodingTreeNode* b) {
    if (a == nullptr && b == nullptr) return true;
    if (a == nullptr && b != nullptr) return false;
    if (a != nullptr && b == nullptr) return false;

    if (a->isLeaf()) {
        if (a->ch != b->ch) return false;
    } else {
        if (!areEqual(a->zero, b->zero)) return false;
        if (!areEqual(a->one, b->one)) return false;
    }

    return true;
}

/* * * * * * Test Cases Below This Point * * * * * */

STUDENT_TEST("Create example tree and test clean up") {
    EncodingTreeNode* tree = createExampleTree();
    deallocateTree(tree);
    tree = nullptr;
}

STUDENT_TEST("areEqual: Two empty trees are equal") {
    EncodingTreeNode* tree1 = nullptr;
    EncodingTreeNode* tree2 = nullptr;

    EXPECT(areEqual(tree1, tree2));
}

STUDENT_TEST("areEqual: compare empty and simple tree") {
    EncodingTreeNode* tree1 = nullptr;
    EncodingTreeNode* tree2 = new EncodingTreeNode(new EncodingTreeNode('R'), new EncodingTreeNode('Q'));

    EXPECT(!areEqual(tree1, tree2));

    deallocateTree(tree2);
    tree2 = nullptr;
}

STUDENT_TEST("areEqual: compare two simple trees") {
    EncodingTreeNode* tree1 = new EncodingTreeNode(new EncodingTreeNode('R'), new EncodingTreeNode('Q'));
    EncodingTreeNode* tree2 = new EncodingTreeNode(new EncodingTreeNode('R'), new EncodingTreeNode('Q'));

    EXPECT(areEqual(tree1, tree2));

    EncodingTreeNode* tree2Zero = tree2->zero;
    tree2->zero = tree2->one;
    tree2->one = tree2Zero;
    tree2->one->ch = 'W';

    EXPECT(!areEqual(tree1, tree2));

    deallocateTree(tree1);
    tree1 = nullptr;
    deallocateTree(tree2);
    tree2 = nullptr;
}

STUDENT_TEST("areEqual: compare example and simple trees") {
    EncodingTreeNode* tree1 = new EncodingTreeNode(new EncodingTreeNode('R'), new EncodingTreeNode('Q'));
    EncodingTreeNode* tree2 = createExampleTree();

    EXPECT(!areEqual(tree1, tree2));

    deallocateTree(tree1);
    tree1 = nullptr;
    deallocateTree(tree2);
    tree2 = nullptr;
}

STUDENT_TEST("areEqual: compare two example trees") {
    EncodingTreeNode* tree1 = createExampleTree();
    EncodingTreeNode* tree2 = createExampleTree();

    EXPECT(areEqual(tree1, tree2));

    deallocateTree(tree1);
    tree1 = nullptr;
    deallocateTree(tree2);
    tree2 = nullptr;
}

STUDENT_TEST("areEqual: compare example tree with subtree") {
    EncodingTreeNode* tree1 = createExampleTree();
    EncodingTreeNode* tree2 = tree1->one;

    EXPECT(!areEqual(tree1, tree2));

    deallocateTree(tree1);
    tree1 = nullptr;
    tree2 = nullptr;
}

STUDENT_TEST("buildTreeMap: mapping example tree") {
    EncodingTreeNode* tree = createExampleTree();

    Map<char, Vector<Bit>> treeMap = buildTreeMap(tree);
    Bit zero = 0;
    Bit one = 1;
    Vector<Bit> letterE = {one, one};
    Vector<Bit> letterR = {one, zero, zero};
    Vector<Bit> letterS = {one, zero, one};
    Vector<Bit> letterT = {zero};
    EXPECT_EQUAL(treeMap['E'], letterE);
    EXPECT_EQUAL(treeMap['R'], letterR);
    EXPECT_EQUAL(treeMap['S'], letterS);
    EXPECT_EQUAL(treeMap['T'], letterT);

    deallocateTree(tree);
    tree = nullptr;
}

STUDENT_TEST("encodeText & decodeText: restoring original message") {
    EncodingTreeNode* tree = createExampleTree();
    Bit zero = 0;
    Bit one = 1;

    string plainText = "REST";
    Queue<Bit> encodedText = encodeText(tree, plainText);
    EXPECT_EQUAL(encodedText, {one, zero, zero, one, one, one, zero, one, zero});

    string decodedText = decodeText(tree, encodedText);
    EXPECT_EQUAL(plainText, decodedText);

    string plainText2 = "SETTERS";
    Queue<Bit> encodedText2 = encodeText(tree, plainText2);
    EXPECT_EQUAL(encodedText2, {one, zero, one, one, one, zero, zero, one, one, one, zero, zero, one, zero, one});

    string decodedText2 = decodeText(tree, encodedText2);
    EXPECT_EQUAL(plainText2, decodedText2);

    deallocateTree(tree);
    tree = nullptr;
}

STUDENT_TEST("flattenTree & unflattenTree: restoring original tree") {
    EncodingTreeNode* tree = createExampleTree();

    Queue<Bit> treeShape;
    Queue<char> treeLeaves;
    flattenTree(tree, treeShape, treeLeaves);
    
    EncodingTreeNode* unflat = unflattenTree(treeShape, treeLeaves);

    EXPECT(areEqual(tree, unflat));

    deallocateTree(tree);
    tree = nullptr;
    deallocateTree(unflat);
    unflat = nullptr;
}

STUDENT_TEST("createFrequencyMap: simple map") {
    Map<char, int> frequencyMap = createFrequencyMap("TEEHEE");

    EXPECT_EQUAL(frequencyMap['E'], 4);
    EXPECT_EQUAL(frequencyMap['H'], 1);
    EXPECT_EQUAL(frequencyMap['T'], 1);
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
