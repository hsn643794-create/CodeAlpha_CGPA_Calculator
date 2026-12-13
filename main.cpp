// =====================================================================
// CodeAlpha C++ Internship - Task 1
// Project : CGPA Calculator
// Author  : Hassan Elsayed
// File    : main.cpp  (single file, standard C++ only)
//
// What the program does
//   1. Reads the number of courses in a semester.
//   2. Reads each course name, its credit hours and its letter grade.
//   3. Converts every letter grade to grade points (4.0 scale).
//   4. Computes the semester GPA.
//   5. Computes the cumulative CGPA using previously earned hours and
//      previously earned quality points (both entered by the user).
//   6. Prints a clean result table.
//   7. Saves the semester to "semesters.txt" and can reload and show
//      every saved semester later.
//
// Build : g++ -std=c++17 -Wall -Wextra -o cgpa main.cpp
// Run   : ./cgpa        (Windows: cgpa.exe)
// =====================================================================

#include <cctype>      // for toupper, isspace
#include <cmath>       // for isnan, isinf
#include <cstdlib>     // for strtol, strtod, exit
#include <fstream>     // for ifstream, ofstream
#include <iomanip>     // for setw, setprecision, fixed
#include <iostream>    // for cin, cout, getline
#include <sstream>     // for istringstream (splitting saved lines)
#include <string>      // for string
#include <vector>      // for vector

using namespace std;

// ---------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------
const string DATA_FILE = "semesters.txt"; // where semesters are saved
const int MIN_HOURS = 1;                  // smallest allowed credit hours for one course
const int MAX_HOURS = 6;                  // largest allowed credit hours for one course
const int MIN_COURSES = 1;                // a semester must have at least one course
const int MAX_COURSES = 20;               // upper limit, keeps the table readable
const int MAX_PREV_HOURS = 300;           // sanity limit for previous credit hours
const double MAX_PREV_POINTS = 1200.0;    // sanity limit for previous quality points

// ---------------------------------------------------------------------
// Data structures
// ---------------------------------------------------------------------

// One course inside a semester.
struct Course {
    string name;    // course name, e.g. "Thermodynamics"
    int hours;      // credit hours
    string grade;   // letter grade, e.g. "B+"
    double points;  // grade points of that letter, e.g. 3.3
};

// The summary of one semester (what we print and what we save).
struct Semester {
    string label;         // name of the semester, e.g. "Fall 2026"
    int semesterHours;    // total credit hours of this semester
    double semesterPoints;// total quality points of this semester
    double gpa;           // semester GPA
    int previousHours;    // credit hours earned before this semester
    double previousPoints;// quality points earned before this semester
    double cgpa;          // cumulative CGPA including this semester
};

// =====================================================================
// Small text helpers
// =====================================================================

// Remove spaces and tabs from both ends of a string.
string trim(const string& text) {
    size_t start = 0;
    size_t end = text.size();
    while (start < end && isspace(static_cast<unsigned char>(text[start]))) start++;
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1]))) end--;
    return text.substr(start, end - start);
}

// Turn a string into upper case, so "b+" and "B+" are treated the same.
string toUpper(string text) {
    for (size_t i = 0; i < text.size(); i++) {
        text[i] = static_cast<char>(toupper(static_cast<unsigned char>(text[i])));
    }
    return text;
}

// Capitalise the first letter of a field name, so error messages that start
// with the field name look like a normal sentence.
string cap(string text) {
    if (!text.empty()) {
        text[0] = static_cast<char>(toupper(static_cast<unsigned char>(text[0])));
    }
    return text;
}

// Read one whole line from the keyboard.
// If the input stream is closed (EOF) we stop the program politely
// instead of looping forever.
string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Exiting the program.\n";
        exit(0);
    }
    return line;
}

// =====================================================================
// Validated input functions
// Every one of them keeps asking until the user types something valid.
// =====================================================================

// Read a whole number inside [low, high].
int readIntInRange(const string& prompt, int low, int high, const string& fieldName) {
    while (true) {
        string raw = trim(readLine(prompt));

        if (raw.empty()) {
            cout << "  Error: " << cap(fieldName) << " cannot be empty. Please type a whole number.\n";
            continue;
        }

        // strtol stops at the first character that is not part of a number.
        char* stop = nullptr;
        long value = strtol(raw.c_str(), &stop, 10);

        if (stop == raw.c_str()) {
            cout << "  Error: \"" << raw << "\" is not a valid entry. " << cap(fieldName)
                 << " must be digits only (for example 3).\n";
            continue;
        }
        if (*stop != '\0') {
            cout << "  Error: \"" << raw << "\" is not a whole number. Do not add letters, "
                 << "spaces or symbols.\n";
            continue;
        }
        if (value < low || value > high) {
            cout << "  Error: " << cap(fieldName) << " must be between " << low << " and " << high
                 << ". You entered " << value << ".\n";
            continue;
        }
        return static_cast<int>(value);
    }
}

// Read a decimal number inside [low, high].
double readDoubleInRange(const string& prompt, double low, double high, const string& fieldName) {
    while (true) {
        string raw = trim(readLine(prompt));

        if (raw.empty()) {
            cout << "  Error: " << cap(fieldName) << " cannot be empty. Please type a number.\n";
            continue;
        }

        char* stop = nullptr;
        double value = strtod(raw.c_str(), &stop);

        if (stop == raw.c_str()) {
            cout << "  Error: \"" << raw << "\" is not a valid entry. " << cap(fieldName)
                 << " must be a number such as 105 or 105.5.\n";
            continue;
        }
        if (*stop != '\0') {
            cout << "  Error: \"" << raw << "\" is not a valid number. Do not add letters or symbols.\n";
            continue;
        }
        if (isnan(value) || isinf(value)) {
            cout << "  Error: that is not a usable number. Please try again.\n";
            continue;
        }
        if (value < low || value > high) {
            cout << "  Error: " << cap(fieldName) << " must be between " << low << " and " << high
                 << ". You entered " << value << ".\n";
            continue;
        }
        return value;
    }
}

// Read a line that must not be empty (used for the semester name and course names).
string readNonEmptyLine(const string& prompt, const string& fieldName) {
    while (true) {
        string raw = trim(readLine(prompt));
        if (raw.empty()) {
            cout << "  Error: " << cap(fieldName) << " cannot be empty.\n";
            continue;
        }
        return raw;
    }
}

// =====================================================================
// Grade scale
// =====================================================================

// Convert one letter grade to grade points on the 4.0 scale.
// Returns -1.0 when the text is not a grade we know.
double gradeToPoints(const string& grade) {
    if (grade == "A+" || grade == "A") return 4.0;
    if (grade == "A-") return 3.7;
    if (grade == "B+") return 3.3;
    if (grade == "B")  return 3.0;
    if (grade == "B-") return 2.7;
    if (grade == "C+") return 2.3;
    if (grade == "C")  return 2.0;
    if (grade == "C-") return 1.7;
    if (grade == "D+") return 1.3;
    if (grade == "D")  return 1.0;
    if (grade == "D-") return 0.7;
    if (grade == "F")  return 0.0;
    return -1.0; // unknown grade
}

// Read a letter grade and return its grade points.
// This is where an invalid grade such as "Z" or "A*" is rejected.
double readGradePoints(const string& prompt) {
    while (true) {
        string raw = toUpper(trim(readLine(prompt)));

        if (raw.empty()) {
            cout << "  Error: the grade cannot be empty. Valid grades are A+, A, A-, B+, B, B-, "
                 << "C+, C, C-, D+, D, D-, F.\n";
            continue;
        }

        double points = gradeToPoints(raw);
        if (points < 0.0) {
            cout << "  Error: \"" << raw << "\" is not a valid grade. Use one of: "
                 << "A+, A, A-, B+, B, B-, C+, C, C-, D+, D, D-, F.\n";
            continue;
        }
        return points;
    }
}

// Print the grade table so the user can see what is accepted.
void printGradeScale() {
    cout << "\n------------- Grade scale (4.0 system) -------------\n";
    const char* letters[] = {"A+", "A", "A-", "B+", "B", "B-", "C+", "C", "C-", "D+", "D", "D-", "F"};
    double values[] = {4.0, 4.0, 3.7, 3.3, 3.0, 2.7, 2.3, 2.0, 1.7, 1.3, 1.0, 0.7, 0.0};
    for (int i = 0; i < 13; i++) {
        cout << "  " << setw(3) << left << letters[i] << " = " << fixed << setprecision(1)
             << values[i] << " grade points\n";
    }
    cout << "----------------------------------------------------\n";
}

// =====================================================================
// Printing
// =====================================================================

// Print one semester: a table of courses, then the totals.
void printSemesterTable(const string& label, const vector<Course>& courses, const Semester& summary) {
    const string line(62, '-');

    cout << "\n" << line << "\n";
    cout << "Semester: " << label << "\n";
    cout << line << "\n";
    cout << left << setw(28) << "Course" << right << setw(9) << "Hours"
         << setw(8) << "Grade" << setw(13) << "Points" << "\n";
    cout << line << "\n";

    for (size_t i = 0; i < courses.size(); i++) {
        cout << left << setw(28) << courses[i].name
             << right << setw(9) << courses[i].hours
             << setw(8) << courses[i].grade
             << setw(13) << fixed << setprecision(1) << courses[i].points << "\n";
    }

    cout << line << "\n";
    cout << left << setw(28) << "Total" << right << setw(9) << summary.semesterHours
         << setw(8) << "" << setw(13) << fixed << setprecision(1) << summary.semesterPoints << "\n";
    cout << line << "\n";
    cout << "Semester GPA  : " << fixed << setprecision(2) << summary.gpa
         << "   (" << summary.semesterPoints << " quality points / "
         << summary.semesterHours << " hours)\n";

    if (summary.previousHours > 0) {
        cout << "Before this semester: " << summary.previousHours << " hours, "
             << fixed << setprecision(1) << summary.previousPoints << " quality points\n";
    } else {
        cout << "Before this semester: none (first semester)\n";
    }

    cout << "Cumulative CGPA: " << fixed << setprecision(2) << summary.cgpa
         << "   (" << (summary.semesterPoints + summary.previousPoints) << " quality points / "
         << (summary.semesterHours + summary.previousHours) << " hours)\n";
    cout << line << "\n";
}

// =====================================================================
// File storage
// =====================================================================

// Add one semester block to the data file. The file is opened in append
// mode, so old semesters are never erased.
bool saveSemester(const Semester& summary, const vector<Course>& courses) {
    ofstream file(DATA_FILE.c_str(), ios::app);
    if (!file) {
        cout << "  Error: could not open \"" << DATA_FILE << "\" for writing.\n";
        return false;
    }

    // Format:  SEMESTER|label|hours|points|gpa|prevHours|prevPoints|cgpa
    //          COURSE|name|hours|grade|points      (one line per course)
    //          END
    file << "SEMESTER|" << summary.label << "|" << summary.semesterHours << "|"
         << fixed << setprecision(2) << summary.semesterPoints << "|" << summary.gpa << "|"
         << summary.previousHours << "|" << summary.previousPoints << "|" << summary.cgpa << "\n";

    for (size_t i = 0; i < courses.size(); i++) {
        file << "COURSE|" << courses[i].name << "|" << courses[i].hours << "|"
             << courses[i].grade << "|" << fixed << setprecision(2) << courses[i].points << "\n";
    }
    file << "END\n";
    file.close();

    cout << "  Saved to \"" << DATA_FILE << "\".\n";
    return true;
}

// Split a line on the '|' character.
vector<string> splitOnPipe(const string& line) {
    vector<string> parts;
    string current;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == '|') {
            parts.push_back(current);
            current.clear();
        } else {
            current += line[i];
        }
    }
    parts.push_back(current);
    return parts;
}

// Load every saved semester from the data file and print a summary table.
// Bad or incomplete lines are skipped, so one damaged line cannot stop
// the whole file from loading.
void showSavedSemesters() {
    ifstream file(DATA_FILE.c_str());
    if (!file) {
        cout << "\nNo saved semesters yet (file \"" << DATA_FILE << "\" not found).\n"
             << "Use option 1 to calculate and save one first.\n";
        return;
    }

    cout << "\n" << string(72, '=') << "\n";
    cout << left << setw(20) << "Semester" << right << setw(9) << "Hours"
         << setw(12) << "Points" << setw(8) << "GPA" << setw(10) << "Prev hrs"
         << setw(10) << "CGPA" << "\n";
    cout << string(72, '=') << "\n";

    string line;
    int savedCount = 0;
    int skipped = 0;

    while (getline(file, line)) {
        if (line.empty()) continue;

        vector<string> parts = splitOnPipe(line);

        // We only care about the summary lines that start with SEMESTER.
        if (parts.size() == 8 && parts[0] == "SEMESTER") {
            string label = parts[1];
            int hours = atoi(parts[2].c_str());
            double points = atof(parts[3].c_str());
            double gpa = atof(parts[4].c_str());
            int prevHours = atoi(parts[5].c_str());
            double cgpa = atof(parts[7].c_str());

            cout << left << setw(20) << label
                 << right << setw(9) << hours
                 << setw(12) << fixed << setprecision(1) << points
                 << setw(8) << fixed << setprecision(2) << gpa
                 << setw(10) << prevHours
                 << setw(10) << fixed << setprecision(2) << cgpa << "\n";
            savedCount++;
        } else if (parts.size() == 8 || parts[0] == "COURSE" || parts[0] == "END") {
            // Course lines and the END marker are valid but not printed here.
            continue;
        } else {
            skipped++;
        }
    }

    cout << string(72, '=') << "\n";
    if (savedCount == 0) {
        cout << "The file exists but contains no complete semester record.\n";
    } else {
        cout << "Loaded " << savedCount << " semester(s) from \"" << DATA_FILE << "\".\n";
    }
    if (skipped > 0) {
        cout << "Skipped " << skipped << " unreadable line(s).\n";
    }
}

// =====================================================================
// Main work: calculate one semester
// =====================================================================
void calculateNewSemester() {
    cout << "\n===== New semester =====\n";
    string label = readNonEmptyLine("Semester name (for example Fall 2026): ", "the semester name");

    int courseCount = readIntInRange("Number of courses (1-" + to_string(MAX_COURSES) + "): ",
                                     MIN_COURSES, MAX_COURSES, "the number of courses");

    vector<Course> courses;
    int totalHours = 0;
    double totalPoints = 0.0;

    for (int i = 0; i < courseCount; i++) {
        cout << "\nCourse " << (i + 1) << " of " << courseCount << ":\n";

        Course course;
        course.name = readNonEmptyLine("  Course name: ", "the course name");

        string hoursPrompt = "  Credit hours (" + to_string(MIN_HOURS) + "-" +
                             to_string(MAX_HOURS) + "): ";
        course.hours = readIntInRange(hoursPrompt, MIN_HOURS, MAX_HOURS, "credit hours");

        // Keep the text the user typed so the error message can show it,
        // and a clean upper-case copy that we compare with the grade table.
        string typed = trim(readLine("  Letter grade (for example A, B+, C-): "));
        course.grade = toUpper(typed);
        while (gradeToPoints(course.grade) < 0.0) {
            if (typed.empty()) {
                cout << "  Error: the grade cannot be empty.\n";
            } else {
                cout << "  Error: \"" << typed << "\" is not a valid grade. Use one of: "
                     << "A+, A, A-, B+, B, B-, C+, C, C-, D+, D, D-, F.\n";
            }
            typed = trim(readLine("  Letter grade: "));
            course.grade = toUpper(typed);
        }
        course.points = gradeToPoints(course.grade);

        totalHours += course.hours;
        totalPoints += course.points * course.hours;
        courses.push_back(course);
    }

    // Previous record, used for the cumulative CGPA.
    cout << "\nEnter your record BEFORE this semester (used for the CGPA).\n";
    int prevHours = readIntInRange("  Previous credit hours (0 if none): ", 0, MAX_PREV_HOURS,
                                   "previous credit hours");

    double prevPoints = 0.0;
    if (prevHours > 0) {
        string prompt = "  Previous quality points (sum of grade points x hours): ";
        prevPoints = readDoubleInRange(prompt, 0.0, MAX_PREV_POINTS, "previous quality points");
    } else {
        cout << "  No previous record, so the CGPA will equal the semester GPA.\n";
    }

    // Build the summary and do the arithmetic.
    Semester summary;
    summary.label = label;
    summary.semesterHours = totalHours;
    summary.semesterPoints = totalPoints;
    summary.previousHours = prevHours;
    summary.previousPoints = prevPoints;

    summary.gpa = (totalHours > 0) ? (totalPoints / totalHours) : 0.0;
    int allHours = totalHours + prevHours;
    double allPoints = totalPoints + prevPoints;
    summary.cgpa = (allHours > 0) ? (allPoints / allHours) : 0.0;

    printSemesterTable(label, courses, summary);

    // Offer to save the result.
    while (true) {
        string answer = toUpper(trim(readLine("\nSave this semester to file? (y/n): ")));
        if (answer == "Y" || answer == "YES") {
            saveSemester(summary, courses);
            break;
        }
        if (answer == "N" || answer == "NO") {
            cout << "  Not saved.\n";
            break;
        }
        cout << "  Error: please answer y or n.\n";
    }
}

// =====================================================================
// Menu
// =====================================================================
void printMenu() {
    cout << "\n=========== CGPA Calculator ===========\n"
         << " 1. Calculate a new semester\n"
         << " 2. Show saved semesters\n"
         << " 3. Show the grade scale\n"
         << " 4. Exit\n"
         << "=======================================\n";
}

int main() {
    cout << "CGPA Calculator - CodeAlpha C++ Task 1\n";
    cout << "Data file: " << DATA_FILE << "\n";

    bool running = true;
    while (running) {
        printMenu();
        int choice = readIntInRange("Choose an option (1-4): ", 1, 4, "the menu option");

        switch (choice) {
            case 1:
                calculateNewSemester();
                break;
            case 2:
                showSavedSemesters();
                break;
            case 3:
                printGradeScale();
                break;
            case 4:
                cout << "\nGoodbye.\n";
                running = false;
                break;
            default:
                // Cannot happen because readIntInRange limits the range,
                // but the branch keeps the switch complete.
                cout << "  Error: unknown option.\n";
                break;
        }
    }
    return 0;
}
