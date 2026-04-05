#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <windows.h>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <set>
#include <algorithm>

namespace fs = std::filesystem;

// ==================== UI 辅助函数 ====================

int getConsoleWidth() {
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        return csbi.srWindow.Right - csbi.srWindow.Left + 1;
    }
    return 60; // 默认宽度
}

void clearScreen() {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    DWORD count;
    DWORD cellCount;

    if (hConsole == INVALID_HANDLE_VALUE) return;

    // 获取缓冲区大小
    if (!GetConsoleScreenBufferInfo(hConsole, &csbi)) return;
    cellCount = csbi.dwSize.X * csbi.dwSize.Y;

    // 用空格填充整个缓冲区
    if (!FillConsoleOutputCharacter(hConsole, (TCHAR)' ', cellCount, {0, 0}, &count)) return;

    // 重置颜色属性
    if (!FillConsoleOutputAttribute(hConsole, csbi.wAttributes, cellCount, {0, 0}, &count)) return;

    // 光标回到左上角
    SetConsoleCursorPosition(hConsole, {0, 0});
}

// 计算字符串的显示宽度（中文字符占2列，ASCII占1列）
int displayWidth(const std::string& s) {
    int w = 0;
    for (size_t i = 0; i < s.size(); ) {
        unsigned char c = s[i];
        if (c >= 0xE0 && c <= 0xEF && i + 2 < s.size()) {
            w += 2; i += 3; // UTF-8 3字节（中文）
        } else if (c >= 0xC0 && c <= 0xDF && i + 1 < s.size()) {
            w += 2; i += 2; // UTF-8 2字节
        } else if (c >= 0xF0 && i + 3 < s.size()) {
            w += 2; i += 4; // UTF-8 4字节
        } else {
            w += 1; i += 1;
        }
    }
    return w;
}

// 将字符串填充到指定显示宽度（右侧填充空格）
std::string padRight(const std::string& s, int targetWidth) {
    int pad = targetWidth - displayWidth(s);
    if (pad <= 0) return s;
    return s + std::string(pad, ' ');
}

// 绘制分界线
void drawDivider(int width) {
    std::cout << std::string(width, '=') << std::endl;
}

// 绘制居中标题头
void drawHeader(const std::string& title, int width) {
    drawDivider(width);
    int titleW = displayWidth(title);
    int pad = (width - titleW) / 2;
    if (pad < 0) pad = 0;
    std::cout << std::string(pad, ' ') << title << std::endl;
    drawDivider(width);
}

// 绘制对称的两个选项（分布于窗口左右两侧）
void drawTwoOptions(const std::string& left, const std::string& right, int width) {
    int halfW = width / 2;
    int leftW = displayWidth(left);
    int rightW = displayWidth(right);

    int leftPad = (halfW - leftW) / 2;
    int rightPad = (halfW - rightW) / 2;
    if (leftPad < 0) leftPad = 0;
    if (rightPad < 0) rightPad = 0;

    std::string leftPart = std::string(leftPad, ' ') + left;
    leftPart = padRight(leftPart, halfW);
    std::string rightPart = std::string(rightPad, ' ') + right;

    std::cout << leftPart << rightPart << std::endl;
}

// 显示完整的UI页面（标题 + 对称两选项 + 分界线 + 输入提示）
std::string showMenuTwoOptions(const std::string& title,
                               const std::string& opt1, const std::string& opt2) {
    int w = getConsoleWidth();
    clearScreen();
    drawHeader(title, w);
    std::cout << std::endl;
    drawTwoOptions(opt1, opt2, w);
    std::cout << std::endl;
    drawDivider(w);
    std::cout << "请输入选项（输入其他字符返回）: ";
    std::string input;
    std::getline(std::cin, input);
    return input;
}

// ==================== 功能辅助函数 ====================

std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y%m%d_%H%M%S");
    return ss.str();
}

struct SaveFileInfo {
    char id;
    std::string relativePath;
    std::string description;
};

std::vector<SaveFileInfo> getSaveFiles() {
    return {
        {'1', "Lobotomy170808state.dat",              "设置存档"},
        {'2', "Lobotomy/etc170808.dat",                "杂项存档"},
        {'3', "Lobotomy/saveData170808.dat",           "主存档"},
        {'4', "Lobotomy/saveGlobal170808.dat",         "全局存档"},
        {'5', "Lobotomy/saveUnlimitV5170808.dat",      "挑战模式存档"},
        {'6', "Lobotomy/creatureData/100014.dat",      "白夜存档"},
    };
}

// 列出备份并让用户选择，无效输入返回空路径（调用方重新进入）
fs::path chooseBackup(const fs::path& backup_type_dir, const std::string& title) {
    int w = getConsoleWidth();

    if (!fs::exists(backup_type_dir)) {
        std::cout << "\n  没有找到任何备份。" << std::endl;
        std::cout << "\n按回车键返回..." << std::endl;
        std::string dummy; std::getline(std::cin, dummy);
        return {};
    }

    std::vector<fs::path> backups;
    for (auto& entry : fs::directory_iterator(backup_type_dir)) {
        if (entry.is_directory()) {
            backups.push_back(entry.path());
        }
    }

    if (backups.empty()) {
        std::cout << "\n  没有找到任何备份。" << std::endl;
        std::cout << "\n按回车键返回..." << std::endl;
        std::string dummy; std::getline(std::cin, dummy);
        return {};
    }

    std::sort(backups.begin(), backups.end());

    while (true) {
        clearScreen();
        drawHeader(title, w);
        std::cout << std::endl;
        std::cout << "  可用的备份：" << std::endl;
        for (size_t i = 0; i < backups.size(); ++i) {
            std::cout << "    " << (i + 1) << ": " << backups[i].filename().string() << std::endl;
        }
        std::cout << std::endl;
        drawDivider(w);
        std::cout << "请输入要选择的备份编号 (输入 0 返回): ";

        std::string input;
        std::getline(std::cin, input);

        if (input == "0") return {};

        int choice = 0;
        try {
            choice = std::stoi(input);
        } catch (...) {
            continue;
        }

        if (choice < 1 || choice > static_cast<int>(backups.size())) {
            continue;
        }

        return backups[choice - 1];
    }
}

// 等待用户按回车后返回
void waitForEnter() {
    std::cout << "\n按回车键返回主菜单..." << std::endl;
    std::string dummy;
    std::getline(std::cin, dummy);
}

// ==================== 主程序 ====================

int main() {
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);

    const char* appdata = std::getenv("APPDATA");
    if (appdata == nullptr) {
        std::cerr << "错误: 无法获取 APPDATA 环境变量。" << std::endl;
        return 1;
    }

    fs::path appdata_path = appdata;
    fs::path project_moon_dir = appdata_path.parent_path() / "LocalLow" / "Project_Moon";
    fs::path save_dir = project_moon_dir / "Lobotomy";

    {
        int w = getConsoleWidth();
        clearScreen();
        drawHeader("LobotomyCorporation 存档管理器", w);
        std::cout << "\n  存档目录: " << save_dir.string() << std::endl;

        if (!fs::exists(save_dir) || !fs::is_directory(save_dir)) {
            std::cerr << "\n  错误: 未找到存档文件夹，请检查游戏是否运行过。" << std::endl;
            std::cout << "\n按回车键退出..." << std::endl;
            std::string dummy; std::getline(std::cin, dummy);
            return 1;
        }

        std::cout << "  存档目录已找到。\n" << std::endl;
        drawDivider(w);
        std::cout << "按回车键继续..." << std::endl;
        std::string dummy; std::getline(std::cin, dummy);
    }

    fs::path backup_base_dir = fs::current_path() / "Backups";
    fs::path full_backup_dir = backup_base_dir / "full";
    fs::path individual_backup_dir = backup_base_dir / "individual";

    // ===== 主循环 =====
    while (true) {
        std::string main_choice = showMenuTwoOptions(
            "LobotomyCorporation 存档管理器 - 主菜单",
            "1: 备份", "2: 恢复"
        );

        if (main_choice == "1") {
            // ===== 备份分支 =====
            while (true) {
                std::string backup_choice = showMenuTwoOptions(
                    "备份",
                    "1: 整体备份", "2: 独立备份"
                );

                if (backup_choice == "1") {
                    // --- 整体备份 ---
                    int w = getConsoleWidth();
                    clearScreen();
                    drawHeader("整体备份", w);

                    if (!fs::exists(full_backup_dir)) {
                        fs::create_directories(full_backup_dir);
                    }

                    std::string timestamp = getCurrentTimestamp();
                    fs::path target = full_backup_dir / ("Backup_" + timestamp);
                    fs::create_directory(target);

                    std::cout << "\n  正在整体备份到:\n  " << target.string() << " ...\n" << std::endl;

                    try {
                        fs::copy(save_dir, target / "Lobotomy",
                                 fs::copy_options::recursive | fs::copy_options::overwrite_existing);
                        std::cout << "  整体备份成功完成！" << std::endl;
                    } catch (const fs::filesystem_error& e) {
                        std::cerr << "  备份失败: " << e.what() << std::endl;
                    }

                    waitForEnter();
                    break;

                } else if (backup_choice == "2") {
                    // --- 独立备份 ---
                    int w = getConsoleWidth();
                    clearScreen();
                    drawHeader("独立备份 - 选择存档", w);

                    auto saveFiles = getSaveFiles();

                    std::cout << std::endl;
                    std::cout << "  请选择要备份的存档（输入数字编号，可多选，如 \"135\"）：" << std::endl;
                    std::cout << std::endl;
                    for (auto& f : saveFiles) {
                        std::cout << "    " << f.id << ": " << f.relativePath
                                  << " (" << f.description << ")" << std::endl;
                    }
                    std::cout << std::endl;
                    drawDivider(w);
                    std::cout << "请输入选项 (输入 0 返回): ";

                    std::string sel;
                    std::getline(std::cin, sel);

                    if (sel == "0") continue; // 回到选择备份方式

                    std::set<char> selected(sel.begin(), sel.end());

                    if (!fs::exists(individual_backup_dir)) {
                        fs::create_directories(individual_backup_dir);
                    }

                    std::string timestamp = getCurrentTimestamp();
                    fs::path target = individual_backup_dir / ("Backup_" + timestamp);
                    fs::create_directory(target);

                    std::cout << "\n  正在独立备份...\n" << std::endl;

                    bool any_success = false;
                    for (auto& f : saveFiles) {
                        if (selected.count(f.id)) {
                            fs::path src = project_moon_dir / f.relativePath;
                            fs::path dst = target / f.relativePath;

                            if (!fs::exists(src)) {
                                std::cout << "    跳过 " << f.relativePath << "（文件不存在）" << std::endl;
                                continue;
                            }

                            fs::create_directories(dst.parent_path());

                            try {
                                fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
                                std::cout << "    已备份: " << f.relativePath
                                          << " (" << f.description << ")" << std::endl;
                                any_success = true;
                            } catch (const fs::filesystem_error& e) {
                                std::cerr << "    备份失败: " << f.relativePath
                                          << " - " << e.what() << std::endl;
                            }
                        }
                    }

                    if (any_success) {
                        std::cout << "\n  独立备份完成！" << std::endl;
                    } else {
                        std::cout << "\n  没有文件被备份。" << std::endl;
                        fs::remove(target);
                    }

                    waitForEnter();
                    break;

                } else {
                    // 无效输入，回到主菜单
                    break;
                }
            }

        } else if (main_choice == "2") {
            // ===== 恢复分支 =====
            while (true) {
                std::string restore_choice = showMenuTwoOptions(
                    "恢复",
                    "1: 整体恢复", "2: 独立恢复"
                );

                if (restore_choice == "1") {
                    // --- 整体恢复 ---
                    fs::path chosen = chooseBackup(full_backup_dir, "整体恢复 - 选择备份");
                    if (chosen.empty()) {
                        continue; // 回到恢复方式选择
                    }

                    int w = getConsoleWidth();
                    clearScreen();
                    drawHeader("整体恢复", w);

                    fs::path src = chosen / "Lobotomy";
                    if (!fs::exists(src)) {
                        std::cerr << "\n  错误: 备份数据损坏，未找到 Lobotomy 文件夹。" << std::endl;
                    } else {
                        std::cout << "\n  正在从 " << chosen.filename().string()
                                  << " 恢复整体备份..." << std::endl;
                        try {
                            fs::copy(src, save_dir,
                                     fs::copy_options::recursive | fs::copy_options::overwrite_existing);
                            std::cout << "  整体恢复成功完成！" << std::endl;
                        } catch (const fs::filesystem_error& e) {
                            std::cerr << "  恢复失败: " << e.what() << std::endl;
                        }
                    }

                    waitForEnter();
                    break;

                } else if (restore_choice == "2") {
                    // --- 独立恢复 ---
                    fs::path chosen = chooseBackup(individual_backup_dir, "独立恢复 - 选择备份");
                    if (chosen.empty()) {
                        continue; // 回到恢复方式选择
                    }

                    int w = getConsoleWidth();
                    clearScreen();
                    drawHeader("独立恢复 - 选择存档", w);

                    auto saveFiles = getSaveFiles();

                    std::cout << std::endl;
                    std::cout << "  该备份中包含以下文件：" << std::endl;
                    std::cout << std::endl;
                    std::vector<SaveFileInfo> available;
                    for (auto& f : saveFiles) {
                        fs::path file_in_backup = chosen / f.relativePath;
                        if (fs::exists(file_in_backup)) {
                            available.push_back(f);
                            std::cout << "    " << f.id << ": " << f.relativePath
                                      << " (" << f.description << ")" << std::endl;
                        }
                    }

                    if (available.empty()) {
                        std::cout << "  该备份中没有可恢复的文件。" << std::endl;
                        waitForEnter();
                        break;
                    }

                    std::cout << std::endl;
                    drawDivider(w);
                    std::cout << "请选择要恢复的存档（可多选如 \"135\"，输入 a 恢复全部，输入 0 返回）: ";

                    std::string sel;
                    std::getline(std::cin, sel);

                    if (sel == "0") continue;

                    std::set<char> selected;
                    if (sel == "a" || sel == "A") {
                        for (auto& f : available) {
                            selected.insert(f.id);
                        }
                    } else {
                        selected.insert(sel.begin(), sel.end());
                    }

                    std::cout << "\n  正在恢复存档...\n" << std::endl;
                    for (auto& f : available) {
                        if (selected.count(f.id)) {
                            fs::path src = chosen / f.relativePath;
                            fs::path dst = project_moon_dir / f.relativePath;

                            fs::create_directories(dst.parent_path());

                            try {
                                fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
                                std::cout << "    已恢复: " << f.relativePath
                                          << " (" << f.description << ")" << std::endl;
                            } catch (const fs::filesystem_error& e) {
                                std::cerr << "    恢复失败: " << f.relativePath
                                          << " - " << e.what() << std::endl;
                            }
                        }
                    }
                    std::cout << "\n  独立恢复完成！" << std::endl;

                    waitForEnter();
                    break;

                } else {
                    // 无效输入，回到主菜单
                    break;
                }
            }

        } else {
            // 无效输入，循环回到主菜单
            continue;
        }
    }

    return 0;
}