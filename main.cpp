#include <cstdint>
#include <fstream>
#include <functional>
#include <iostream>
#include <new>
#include <string>
#include <utility>

enum class Color { RED, BLACK };

struct Node {
  std::string key;
  std::uint64_t value;
  Color color;

  Node *parent;
  Node *left;
  Node *right;
};

class RBtree {
private:
  Node *root;
  Node *nil;
  void destroySubtree(Node *node);
  void insertFixup(Node *node);
  void leftRotate(Node *node);
  void rightRotate(Node *node);
  Node *searchNode(const std::string &key);
  Node *minimum(Node *node);
  void transplant(Node *u, Node *v);
  void deleteFixup(Node *node);
  void deleteNode(Node *node);
  void traverse(const Node *node,
                const std::function<void(const std::string &, std::uint64_t)>
                    &visitor) const;

public:
  RBtree();
  ~RBtree();
  RBtree(const RBtree &) = delete;
  RBtree &operator=(const RBtree &) = delete;

  void clear();
  bool insert(const std::string &key, std::uint64_t value);
  bool find(const std::string &key, std::uint64_t &value);
  bool erase(const std::string &key);
  void forEach(const std::function<void(const std::string &, std::uint64_t)>
                   &visitor) const;
  void swap(RBtree &other) noexcept;
};

RBtree::RBtree() {
  nil = new Node;
  nil->color = Color::BLACK;
  nil->parent = nil;
  nil->left = nil;
  nil->right = nil;
  root = nil;
}

void RBtree::swap(RBtree &other) noexcept {
  std::swap(root, other.root);
  std::swap(nil, other.nil);
  root->parent = nil;
  other.root->parent = other.nil;
  nil->parent = nil;
  other.nil->parent = other.nil;
}

std::string normKey(const std::string &key) {
  std::string res = key;
  for (char &ch : res) {
    if (ch >= 'A' && ch <= 'Z') {
      ch = ch - 'A' + 'a';
    }
  }
  return res;
}

void RBtree::destroySubtree(Node *node) {
  if (node == nil) {
    return;
  }
  destroySubtree(node->left);
  destroySubtree(node->right);
  delete node;
}

void RBtree::clear() {
  destroySubtree(root);
  root = nil;
}

bool RBtree::insert(const std::string &key, std::uint64_t value) {
  std::string normalKey = normKey(key);
  Node *node = new Node;
  try {
    node->key = normalKey;
  } catch (...) {
    delete node;
    throw;
  }
  node->value = value;
  node->color = Color::RED;
  node->right = nil;
  node->left = nil;

  if (root == nil) {
    root = node;
    node->parent = nil;
  } else {
    Node *curr = root;
    while (true) {
      if (normalKey < curr->key) {
        if (curr->left == nil) {
          curr->left = node;
          node->parent = curr;
          break;
        }
        curr = curr->left;
      } else if (normalKey > curr->key) {
        if (curr->right == nil) {
          curr->right = node;
          node->parent = curr;
          break;
        }
        curr = curr->right;
      } else {
        delete node;
        return false;
      }
    }
  }

  insertFixup(node);
  return true;
}

void RBtree::insertFixup(Node *node) {
  while (node->parent->color == Color::RED) {
    if (node->parent == node->parent->parent->left) {
      Node *uncle = node->parent->parent->right;
      if (uncle->color == Color::RED) {
        node->parent->color = Color::BLACK;
        uncle->color = Color::BLACK;
        node->parent->parent->color = Color::RED;
        node = node->parent->parent;
      } else {
        if (node == node->parent->right) {
          node = node->parent;
          leftRotate(node);
        }
        node->parent->color = Color::BLACK;
        node->parent->parent->color = Color::RED;
        rightRotate(node->parent->parent);
      }
    } else {
      Node *uncle = node->parent->parent->left;
      if (uncle->color == Color::RED) {
        node->parent->color = Color::BLACK;
        uncle->color = Color::BLACK;
        node->parent->parent->color = Color::RED;
        node = node->parent->parent;
      } else {
        if (node == node->parent->left) {
          node = node->parent;
          rightRotate(node);
        }
        node->parent->color = Color::BLACK;
        node->parent->parent->color = Color::RED;
        leftRotate(node->parent->parent);
      }
    }
  }
  root->color = Color::BLACK;
}

void RBtree::deleteNode(Node *z) {
  Node *y = z;
  Node *x;
  Color originalColor = y->color;
  if (z->left == nil) {
    x = z->right;
    transplant(z, z->right);
  } else if (z->right == nil) {
    x = z->left;
    transplant(z, z->left);
  } else {
    y = minimum(z->right);
    originalColor = y->color;
    x = y->right;
    if (y->parent == z) {
      x->parent = y;
    } else {
      transplant(y, y->right);
      y->right = z->right;
      y->right->parent = y;
    }
    transplant(z, y);
    y->left = z->left;
    y->left->parent = y;
    y->color = z->color;
  }
  delete z;
  if (originalColor == Color::BLACK) {
    deleteFixup(x);
  }
}

void RBtree::deleteFixup(Node *node) {
  while (node != root && node->color == Color::BLACK) {
    if (node == node->parent->left) {
      Node *sibling = node->parent->right;

      if (sibling->color == Color::RED) {
        sibling->color = Color::BLACK;
        node->parent->color = Color::RED;
        leftRotate(node->parent);
        sibling = node->parent->right;
      }

      if (sibling->left->color == Color::BLACK &&
          sibling->right->color == Color::BLACK) {
        sibling->color = Color::RED;
        node = node->parent;
      } else {
        if (sibling->right->color == Color::BLACK) {
          sibling->left->color = Color::BLACK;
          sibling->color = Color::RED;
          rightRotate(sibling);
          sibling = node->parent->right;
        }

        sibling->color = node->parent->color;
        node->parent->color = Color::BLACK;
        sibling->right->color = Color::BLACK;
        leftRotate(node->parent);
        node = root;
      }
    } else {
      Node *sibling = node->parent->left;

      if (sibling->color == Color::RED) {
        sibling->color = Color::BLACK;
        node->parent->color = Color::RED;
        rightRotate(node->parent);
        sibling = node->parent->left;
      }

      if (sibling->right->color == Color::BLACK &&
          sibling->left->color == Color::BLACK) {
        sibling->color = Color::RED;
        node = node->parent;
      } else {
        if (sibling->left->color == Color::BLACK) {
          sibling->right->color = Color::BLACK;
          sibling->color = Color::RED;
          leftRotate(sibling);
          sibling = node->parent->left;
        }

        sibling->color = node->parent->color;
        node->parent->color = Color::BLACK;
        sibling->left->color = Color::BLACK;
        rightRotate(node->parent);
        node = root;
      }
    }
  }
  node->color = Color::BLACK;
}

Node *RBtree::searchNode(const std::string &key) {
  std::string normalKey = normKey(key);
  Node *curr = root;

  while (curr != nil) {
    if (normalKey == curr->key) {
      return curr;
    }
    if (normalKey < curr->key) {
      curr = curr->left;
    } else {
      curr = curr->right;
    }
  }
  return nil;
}

void RBtree::leftRotate(Node *x) {
  Node *y = x->right;
  x->right = y->left;

  if (y->left != nil) {
    y->left->parent = x;
  }

  y->parent = x->parent;

  if (x->parent == nil) {
    root = y;
  } else if (x == x->parent->left) {
    x->parent->left = y;
  } else {
    x->parent->right = y;
  }

  y->left = x;
  x->parent = y;
}

void RBtree::rightRotate(Node *y) {
  Node *x = y->left;
  y->left = x->right;

  if (x->right != nil) {
    x->right->parent = y;
  }

  x->parent = y->parent;

  if (y->parent == nil) {
    root = x;
  } else if (y == y->parent->right) {
    y->parent->right = x;
  } else {
    y->parent->left = x;
  }

  x->right = y;
  y->parent = x;
}

Node *RBtree::minimum(Node *node) {
  while (node->left != nil) {
    node = node->left;
  }
  return node;
}

void RBtree::transplant(Node *u, Node *v) {
  if (u->parent == nil) {
    root = v;
  } else if (u == u->parent->left) {
    u->parent->left = v;
  } else {
    u->parent->right = v;
  }
  v->parent = u->parent;
}

bool RBtree::erase(const std::string &key) {
  Node *node = searchNode(key);
  if (node == nil) {
    return false;
  }
  deleteNode(node);
  return true;
}

bool RBtree::find(const std::string &key, std::uint64_t &value) {
  Node *node = searchNode(key);
  if (node == nil) {
    return false;
  }
  value = node->value;
  return true;
}

void RBtree::traverse(const Node *node,
                      const std::function<void(const std::string &,
                                               std::uint64_t)> &visitor) const {
  if (node == nil) {
    return;
  }
  traverse(node->left, visitor);
  visitor(node->key, node->value);
  traverse(node->right, visitor);
}

void RBtree::forEach(const std::function<void(const std::string &,
                                              std::uint64_t)> &visitor) const {
  traverse(root, visitor);
}

class Dict {
private:
  RBtree tree;

public:
  bool insert(const std::string &key, std::uint64_t value);
  bool find(const std::string &key, std::uint64_t &value);
  bool erase(const std::string &key);
  void clear();
  void forEach(const std::function<void(const std::string &, std::uint64_t)>
                   &visitor) const;
  bool save(const std::string &path, std::string &error) const;
  bool load(const std::string &path, std::string &error);
  void swap(Dict &other) noexcept;
};

bool Dict::insert(const std::string &key, std::uint64_t value) {
  return tree.insert(key, value);
}

bool Dict::find(const std::string &key, std::uint64_t &value) {
  return tree.find(key, value);
}

bool Dict::erase(const std::string &key) { return tree.erase(key); }

void Dict::clear() { tree.clear(); }

void Dict::forEach(const std::function<void(const std::string &, std::uint64_t)>
                       &visitor) const {
  tree.forEach(visitor);
}

void Dict::swap(Dict &other) noexcept { tree.swap(other.tree); }

bool Dict::save(const std::string &path, std::string &error) const {
  std::ofstream file(path, std::ios::binary | std::ios::trunc);
  if (!file.is_open()) {
    error = "cannot open file for writing";
    return false;
  }
  file.write("RBD1", 4);
  std::uint64_t count = 0;
  forEach([&count](const std::string &, std::uint64_t) { ++count; });
  for (int i = 0; i < 8; ++i) {
    unsigned char byte = static_cast<unsigned char>((count >> (8 * i)) & 0xFF);
    file.put(static_cast<char>(byte));
  }
  if (!file) {
    error = "failed to write file header";
    return false;
  }
  bool success = true;
  forEach([&](const std::string &key, std::uint64_t value) {
    if (!success) {
      return;
    }
    std::uint16_t length = static_cast<std::uint16_t>(key.size());
    for (int i = 0; i < 2; ++i) {
      unsigned char byte =
          static_cast<unsigned char>((length >> (8 * i)) & 0xFF);
      file.put(static_cast<char>(byte));
    }
    file.write(key.data(), static_cast<std::streamsize>(key.size()));
    for (int i = 0; i < 8; ++i) {
      unsigned char byte =
          static_cast<unsigned char>((value >> (8 * i)) & 0xFF);
      file.put(static_cast<char>(byte));
    }
    if (!file) {
      success = false;
    }
  });
  if (!success) {
    error = "failed to write dictionary data";
    return false;
  }
  file.close();
  if (file.fail()) {
    error = "failed to close file";
    return false;
  }
  return true;
}

bool Dict::load(const std::string &path, std::string &error) {
  std::ifstream file(path, std::ios::binary);
  if (!file.is_open()) {
    error = "cannot open file for reading";
    return false;
  }
  char signature[4];
  file.read(signature, 4);
  if (!file) {
    error = file.bad() ? "failed to read file" : "invalid file format";
    return false;
  }
  if (std::string(signature, 4) != "RBD1") {
    error = "invalid file format";
    return false;
  }
  unsigned char countBytes[8];
  file.read(reinterpret_cast<char *>(countBytes), 8);
  if (!file) {
    error = file.bad() ? "failed to read file" : "invalid file format";
    return false;
  }
  std::uint64_t count = 0;
  for (int i = 0; i < 8; ++i) {
    count |= static_cast<std::uint64_t>(countBytes[i]) << (8 * i);
  }
  Dict temp;
  for (std::uint64_t i = 0; i < count; ++i) {
    unsigned char lengthBytes[2];
    file.read(reinterpret_cast<char *>(lengthBytes), 2);
    if (!file) {
      error = file.bad() ? "failed to read file" : "invalid file format";
      return false;
    }
    std::uint16_t keyLength = static_cast<std::uint16_t>(lengthBytes[0]) |
                              (static_cast<std::uint16_t>(lengthBytes[1]) << 8);
    if (keyLength == 0 || keyLength > 256) {
      error = "invalid file format";
      return false;
    }
    std::string key(keyLength, '\0');
    file.read(&key[0], keyLength);
    if (!file) {
      error = file.bad() ? "failed to read file" : "invalid file format";
      return false;
    }
    for (char ch : key) {
      if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))) {
        error = "invalid file format";
        return false;
      }
    }
    unsigned char valueBytes[8];
    file.read(reinterpret_cast<char *>(valueBytes), 8);
    if (!file) {
      error = file.bad() ? "failed to read file" : "invalid file format";
      return false;
    }
    std::uint64_t value = 0;
    for (int j = 0; j < 8; ++j) {
      value |= static_cast<std::uint64_t>(valueBytes[j]) << (8 * j);
    }
    if (!temp.insert(key, value)) {
      error = "invalid file format";
      return false;
    }
  }
  if (file.peek() != std::char_traits<char>::eof()) {
    error = "invalid file format";
    return false;
  }
  if (file.bad()) {
    error = "failed to read file";
    return false;
  }
  swap(temp);
  return true;
}

RBtree::~RBtree() {
  clear();
  delete nil;
}

int main() {
  Dict dict;
  std::string command;
  while (std::cin >> command) {
    try {
      if (command == "+") {
        std::string key;
        std::uint64_t value;
        std::cin >> key >> value;
        if (dict.insert(key, value)) {
          std::cout << "OK\n";
        } else {
          std::cout << "Exist\n";
        }
      } else if (command == "-") {
        std::string key;
        std::cin >> key;
        if (dict.erase(key)) {
          std::cout << "OK\n";
        } else {
          std::cout << "NoSuchWord\n";
        }
      } else if (command == "!") {
        std::string operation;
        std::string path;
        std::cin >> operation >> path;
        if (operation == "Save") {
          std::string error;
          if (dict.save(path, error)) {
            std::cout << "OK\n";
          } else {
            std::cout << "ERROR: " << error << "\n";
          }
        } else if (operation == "Load") {
          std::string error;
          if (dict.load(path, error)) {
            std::cout << "OK\n";
          } else {
            std::cout << "ERROR: " << error << "\n";
          }
        }
      } else {
        std::uint64_t value;

        if (dict.find(command, value)) {
          std::cout << "OK: " << value << "\n";
        } else {
          std::cout << "NoSuchWord\n";
        }
      }
    } catch (const std::bad_alloc &) {
      std::cout << "ERROR: not enough memory\n";
    }
  }
  return 0;
}