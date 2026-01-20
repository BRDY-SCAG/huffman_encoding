#include <iostream>
#include <fstream>
#include <queue>
#include <unordered_map>
#include <vector>
#include <bitset>
#include <string>

struct Node
{
    unsigned char ch;
    int freq;
    Node *left, *right;

    Node(unsigned char c, int f) : ch(c), freq(f), left(nullptr), right(nullptr) {}
};

struct Compare
{
    bool operator()(Node *l, Node *r)
    {
        return l->freq > r->freq;
    }
};

class HuffmanEncoder
{

private:
    Node *root;
    std::unordered_map<unsigned char, std::string> huffmanCodes;
    std::unordered_map<unsigned char, int> frequencies;

    void countFrequencies(const std::string &filename)
    {
        std::ifstream file(filename, std::ios::binary);

        if (!file)
        {
            throw std::runtime_error("Could not open file for reading frequencies.");
        }

        unsigned char byte;

        while (file.read(reinterpret_cast<char *>(&byte), 1))
        {
            frequencies[byte]++;
        }
        file.close();
    }

    Node *buildHuffmanTree()
    {
        std::priority_queue<Node *, std::vector<Node *>, Compare> pq;

        for (const auto &pair : frequencies)
        {
            pq.push(new Node(pair.first, pair.second));
        }

        if (pq.size() == 1)
        {
            Node *single = pq.top();
            Node *newRoot = new Node('\0', single->freq);
            newRoot->left = single;
            return newRoot;
        }

        while (pq.size() > 1)
        {
            Node *left = pq.top();
            pq.pop();
            Node *right = pq.top();
            pq.pop();

            Node *parent = new Node('\0', left->freq + right->freq);
            parent->left = left;
            parent->right = right;

            pq.push(parent);
        }
        return pq.top();
    }

    void generateCodes(Node *node, const std::string &code)
    {
        if (!node)
            return;

        if (!node->left && !node->right)
        {
            huffmanCodes[node->ch] = code.empty() ? "0" : code;
        }

        generateCodes(node->left, code + "0");
        generateCodes(node->right, code + "1");
    }

    void serializeTree(Node *node, std::ofstream &out)
    {
        if (!node)
            return;

        if (!node->left && !node->right)
        {
            out.put('1');
            out.put(node->ch);
        }
        else
        {
            out.put('0');
            serializeTree(node->left, out);
            serializeTree(node->right, out);
        }
    }

    Node *deserializeTree(std::ifstream &in)
    {
        char flag;
        if (!in.get(flag))
            return nullptr;

        if (flag == '1')
        {
            unsigned char ch;
            in.read(reinterpret_cast<char *>(&ch), 1);
            return new Node(ch, 0);
        }
        else
        {
            Node *node = new Node('\0', 0);
            node->left = deserializeTree(in);
            node->right = deserializeTree(in);

            return node;
        }
    }

    void writeBits(const std::string &bitString, std::ofstream &out)
    {
        unsigned char buffer = 0;
        int bitCount = 0;

        for (char bit : bitString)
        {
            buffer = (buffer << 1) | (bit - '0');
            bitCount++;

            if (bitCount == 8)
            {
                out.put(buffer);
                buffer = 0;
                bitCount = 0;
            }
        }

        if (bitCount > 0)
        {
            buffer <<= (8 - bitCount);
            out.put(buffer);
        }

        out.put(bitCount == 0 ? 8 : bitCount);
    }

public:
    void compress(const std::string &inputFile, const std::string &outputFile)
    {
        std::cout << "Compressing file: " << inputFile << "...\n";

        countFrequencies(inputFile);

        if (frequencies.empty())
        {
            throw std::runtime_error("Input file is empty.");
        }

        root = buildHuffmanTree();
        generateCodes(root, "");

        std::cout << "\nHuffman Codes:\n";
        for (const auto &pair : huffmanCodes)
        {
            std::cout << "Byte " << (int)(unsigned char)pair.first
                      << ": " << pair.second << "\n";
        }

        std::ofstream out(outputFile, std::ios::binary);
        if (!out)
        {
            throw std::runtime_error("Cannot create output file");
        }

        serializeTree(root, out);

        std::ifstream in(inputFile, std::ios::binary);
        std::string encodedBits;
        unsigned char byte;

        while (in.read(reinterpret_cast<char *>(&byte), 1))
        {
            encodedBits += huffmanCodes[byte];

            if (encodedBits.size() > 1000000)
            {
                size_t byteBoundary = (encodedBits.size() / 8) * 8;
                std::string toWrite = encodedBits.substr(0, byteBoundary);
                encodedBits = encodedBits.substr(byteBoundary);

                for (size_t i = 0; i < toWrite.size(); i += 8)
                {
                    unsigned char outByte = 0;
                    for (int j = 0; j < 8; j++)
                    {
                        outByte = (outByte << 1) | (toWrite[i + j] - '0');
                    }
                    out.put(outByte);
                }
            }
        }
        in.close();

        writeBits(encodedBits, out);
        out.close();

        std::ifstream inSize(inputFile, std::ios::binary | std::ios::ate);
        std::ifstream outSize(outputFile, std::ios::binary | std::ios::ate);

        long originalSize = inSize.tellg();
        long compressedSize = outSize.tellg();

        std::cout << "\nCompression complete!\n";
        std::cout << "Original size: " << originalSize << " bytes\n";
        std::cout << "Compressed size: " << compressedSize << " bytes\n";
        std::cout << "Compression ratio: "
                  << (100.0 * compressedSize / originalSize) << "%\n";
    }

    void decompress(const std::string &inputFile, const std::string &outputFile)
    {
        std::cout << "Decompressing " << inputFile << "...\n";

        std::ifstream in(inputFile, std::ios::binary);
        if (!in)
        {
            throw std::runtime_error("Cannot open compressed file");
        }

        root = deserializeTree(in);

        std::ofstream out(outputFile, std::ios::binary);
        if (!out)
        {
            throw std::runtime_error("Cannot create output file");
        }

        Node *current = root;
        unsigned char byte;
        std::vector<unsigned char> bytes;

        while (in.read(reinterpret_cast<char *>(&byte), 1))
        {
            bytes.push_back(byte);
        }
        in.close();

        if (bytes.empty())
            return;

        int paddingBits = bytes.back();
        bytes.pop_back();

        for (size_t i = 0; i < bytes.size(); i++)
        {
            int bitsToRead = (i == bytes.size() - 1) ? paddingBits : 8;

            for (int bit = 7; bit >= 8 - bitsToRead; bit--)
            {
                bool goRight = (bytes[i] >> bit) & 1;

                if (goRight)
                {
                    current = current->right;
                }
                else
                {
                    current = current->left;
                }

                if (!current->left && !current->right)
                {
                    out.put(current->ch);
                    current = root;
                }
            }
        }

        out.close();
        std::cout << "Decompression complete!\n";
    }
};

int main(int argc, char *argv[])
{
    if (argc < 4)
    {
        std::cout << "Usage:\n";
        std::cout << "  Compress:   " << argv[0] << " -c <input_file> <output_file>\n";
        std::cout << "  Decompress: " << argv[0] << " -d <input_file> <output_file>\n";
        return 1;
    }

    HuffmanEncoder encoder;
    std::string mode = argv[1];
    std::string inputFile = argv[2];
    std::string outputFile = argv[3];

    try
    {
        if (mode == "-c")
        {
            encoder.compress(inputFile, outputFile);
        }
        else if (mode == "-d")
        {
            encoder.decompress(inputFile, outputFile);
        }
        else
        {
            std::cout << "Invalid mode. Use -c for compress or -d for decompress\n";
            return 1;
        }
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}