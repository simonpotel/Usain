#include "Arch/Columns.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace {

struct StackNode {
    const nlohmann::json* node;
    std::string prefix;
    std::size_t depth;
};

// this function throws an error if the file cannot be read.
std::uintmax_t file_size_or_throw(const std::filesystem::path& file_path) {
    std::error_code ec;
    const auto size = std::filesystem::file_size(file_path, ec);
    if (ec) {
        throw std::runtime_error("Error: Cannot read file: " + file_path.string());
    }
    return size;
}

// this function walks the JSON and collects the columns.
void collect_columns(const nlohmann::json& root, ColumnSet& out, const IngestionLimits& limits) {
    std::vector<StackNode> stack; // we use a stack to avoid recursion
    stack.reserve(64); // we reserve 64 nodes to avoid reallocations
    stack.push_back(StackNode{.node = &root, .prefix = "", .depth = 0});
    std::size_t visited_nodes = 0; // we keep track of the number of visited nodes

    while (!stack.empty()) {
        StackNode current = std::move(stack.back()); // we pop the last node from the stack
        stack.pop_back();
        const nlohmann::json* node = current.node; // current node being processed
        const std::string& prefix = current.prefix; // current prefix being processed
        const std::size_t depth = current.depth; // current depth being processed

        ++visited_nodes;
        // limits
        if (visited_nodes > limits.max_nodes) {
            throw std::runtime_error("Error: Too many JSON nodes");
        }
        if (depth > limits.max_depth) {
            throw std::runtime_error("Error: Max JSON depth reached");
        }

        if (node->is_object()) {
            for (auto it = node->cbegin(); it != node->cend(); ++it) {
                const std::string key = it.key();
                if (key.size() > limits.max_key_length) {
                    throw std::runtime_error("Error: JSON key is too long"); // limit
                }
                const std::string path = prefix.empty() ? key : (prefix + "." + key); // we build the path
                if (path.size() > limits.max_path_length) {
                    throw std::runtime_error("Error: JSON path is too long"); // limit
                }
                // we add the path to the set of columns
                out.insert(path);
                stack.push_back(StackNode{.node = &it.value(), .prefix = path, .depth = depth + 1}); // we push the new node onto the stack
            }
            continue;
        }

        if (node->is_array()) {
            const std::string array_path = prefix.empty() ? "[]" : (prefix + "[]"); // we build the array path
            if (array_path.size() > limits.max_path_length) {
                throw std::runtime_error("Error: JSON array path is too long");
            }
            out.insert(array_path); // we add the array path to the set of columns
            for (const auto& item : *node) {
                stack.push_back(StackNode{.node = &item, .prefix = array_path, .depth = depth + 1}); // we push the new node onto the stack
            }
        }
    }
}

}  // namespace

ColumnSet deduce_columns(const nlohmann::json& value, const IngestionLimits& limits) {
    ColumnSet result; // we create a set of columns
    collect_columns(value, result, limits);
    return result;
}

ColumnSet get_columns(const std::filesystem::path& file_path, const IngestionLimits& limits) {
    if (!std::filesystem::exists(file_path)) { // we check if the file exists
        throw std::runtime_error("Error: JSON file does not exist: " + file_path.string());
    }
    if (!std::filesystem::is_regular_file(file_path)) { // we check if the file is a regular file
        throw std::runtime_error("Error: Input must be a regular file: " + file_path.string());
    }
    if (file_size_or_throw(file_path) > limits.max_file_size_bytes) { // we check if the file is too large
        throw std::runtime_error("Error: JSON file is too large");
    }

    std::ifstream input(file_path, std::ios::in | std::ios::binary); // we open the file
    if (!input.is_open()) {
        throw std::runtime_error("Error: Failed to open JSON file: " + file_path.string());
    }

    nlohmann::json value; // we parse the JSON file
    try {
        input >> value;
    } catch (const nlohmann::json::parse_error& ex) {
        throw std::runtime_error(std::string("Error: Invalid JSON content: ") + ex.what()); // we throw an error if the JSON is invalid
    }
    return deduce_columns(value, limits);
}
