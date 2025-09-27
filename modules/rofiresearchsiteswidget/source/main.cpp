#include <iostream>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <ranges>
#include <expected>
#include <print>
#include <cstdlib>
#include <array>

#include <unistd.h>
#include <sys/wait.h>

std::string read_all_from_fd(int fd) {
    std::string content;
    std::array<char, 256> buffer;
    ssize_t bytes_read;
    while ((bytes_read = read(fd, buffer.data(), buffer.size())) > 0) {
        content.append(buffer.data(), bytes_read);
    }
    return content;
}

std::expected<std::string, std::string> run_rofi(std::string_view input, std::string_view prompt) {
    int pipe_to_child[2];
    int pipe_from_child[2];

    if (pipe(pipe_to_child) == -1 || pipe(pipe_from_child) == -1) {
        return std::unexpected("Failed to create pipes");
    }

    pid_t pid = fork();

    if (pid == -1) {
        return std::unexpected("Failed to fork process");
    }

    if (pid == 0) {
        dup2(pipe_to_child[0], STDIN_FILENO);
        dup2(pipe_from_child[1], STDOUT_FILENO);

        close(pipe_to_child[0]);
        close(pipe_to_child[1]);
        close(pipe_from_child[0]);
        close(pipe_from_child[1]);

        execlp("rofi", "rofi", "-dmenu", "-p", prompt.data(), nullptr);
        std::println(stderr, "Fatal: execlp failed. Is rofi installed?");
        _exit(127);
    } else {
        close(pipe_to_child[0]);
        close(pipe_from_child[1]);

        write(pipe_to_child[1], input.data(), input.size());
        close(pipe_to_child[1]);

        std::string choice = read_all_from_fd(pipe_from_child[0]);
        close(pipe_from_child[0]);

        int status;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
            return "";
        }

        if (!choice.empty() && choice.back() == '\n') {
            choice.pop_back();
        }

        return choice;
    }
}

int main() {
    const std::map<std::string_view, std::map<std::string_view, std::string_view>> categorized_sites = {
        {"📰 News", {
            {" Hacker News", "https://news.ycombinator.com/"},
            {"󰒋 Lobste.rs", "https://lobste.rs/"},
            {" Ars Technica", "https://arstechnica.com/"},
            {"󰚦 IEEE Spectrum", "https://spectrum.ieee.org/robotics"},
            {"󱦅 The Robot Report", "https://www.therobotreport.com/"},
            {"󰠠 NASA", "https://www.nasa.gov/"},
            {" Space.com", "https://www.space.com/"},
            {"󰞠 Physics Today", "https://physicstoday.scitation.org/"},
            {"󰨬 CERN", "https://home.cern/"},
            {"󰜷 Robotics.org (RIA)", "https://www.robotics.org/"}
        }},
        {"🔬 Research", {
            {" Google Scholar", "https://scholar.google.com/"},
            {" arXiv (All)", "https://arxiv.org/"},
            {"󰇧 PubMed", "https://pubmed.ncbi.nlm.nih.gov/"},
            {"󰗚 ACM Digital Library", "https://dl.acm.org/"},
            {" BioRxiv", "https://www.biorxiv.org/"},
            {"󰂦 Bioline", "https://www.bioline.org.br/"},
            {" Nature", "https://www.nature.com/"},
            {"󰥩 Cell Press", "https://www.cell.com/"},
            {" APS Physics", "https://physics.aps.org/"},
            {"󰣆 ROS.org", "https://www.ros.org/"},
            {" Stack Overflow", "https://stackoverflow.com/"}
        }}
    };

    std::string category_input;
    for (const auto& key : std::views::keys(categorized_sites)) {
        category_input.append(key);
        category_input.push_back('\n');
    }

    while (true) {
        auto category_result = run_rofi(category_input, "Choose a type");
        if (!category_result || category_result->empty()) {
            std::println("No type selected. Exiting.");
            break;
        }

        const std::string& category_choice = *category_result;
        if (!categorized_sites.contains(category_choice)) {
            break;
        }

        const auto& sites = categorized_sites.at(category_choice);
        std::string site_input;
        for (const auto& key : std::views::keys(sites)) {
            site_input.append(key);
            site_input.push_back('\n');
        }

        auto site_result = run_rofi(site_input, category_choice);
        if (!site_result || site_result->empty()) {
            continue;
        }

        const std::string& site_choice = *site_result;
        if (sites.contains(site_choice)) {
            std::string command = "firefox '";
            command.append(sites.at(site_choice));
            command.push_back('\'');
            std::system(command.c_str());
            break;
        }
    }

    return 0;
}


