#include <iostream>
#include <fstream>
#include <vector>
#include <memory>
#include <windows.h>
#include "FileSelector.h"
#include "CPUHasher.h"
#ifdef USE_OPENCL
#include "OpenCLHasher.h"
#endif

using namespace std;

vector<uint8_t> readFile(const string& filename) {
	ifstream file(filename, ios::binary | ios::ate);
	if (!file.is_open()) {
		throw runtime_error("Не вдалося відкрити файл");
	}

	streamsize size = file.tellg();
	file.seekg(0, ios::beg);

	vector<uint8_t> buffer(size);
	if (!file.read((char*)buffer.data(), size)) {
		throw runtime_error("Помилка читання файлу");
	}

	return buffer;
}

int main() {
	setlocale(LC_ALL, "ukr");
	SetConsoleOutputCP(CP_UTF8);

	cout << "MD5 Hash Calculator" << endl << endl;

	string filename = FileSelector::selectFile();
	if (filename.empty()) {
		cout << "Файл не вибрано" << endl;
		system("pause");
		return 1;
	}

	cout << "Вибрано файл: " << filename << endl << endl;

	try {
		cout << "Оберіть варіант обчислення:" << endl;
		cout << "1. Варіант 1: Завантажити весь файл в пам'ять" << endl;
		cout << "2. Варіант 2: Читати файл чанками по 4МБ" << endl;
		cout << endl << "Ваш вибір (1 або 2): ";

		int variant;
		cin >> variant;

		if (variant != 1 && variant != 2) {
			cout << "Невірний вибір" << endl;
			system("pause");
			return 1;
		}

		cout << endl;

		vector<unique_ptr<MD5Hasher>> hashers;
		hashers.push_back(make_unique<CPUHasher>());

#ifdef USE_OPENCL
		auto openclDevices = OpenCLHasher::getAvailableDevices();
		for (auto* dev : openclDevices) {
			hashers.push_back(unique_ptr<MD5Hasher>(dev));
		}
#endif

		cout << "Доступні методи обчислення:" << endl;
		for (size_t i = 0; i < hashers.size(); i++) {
			cout << i + 1 << ". " << hashers[i]->getName() << endl;
		}

		cout << endl << "Оберіть метод (1-" << hashers.size() << "): ";
		int choice;
		cin >> choice;

		if (choice < 1 || choice >(int)hashers.size()) {
			cout << "Невірний вибір" << endl;
			system("pause");
			return 1;
		}

		for (int i = 0; i < 5; i++) {

			LARGE_INTEGER frequency, start, end;
			QueryPerformanceFrequency(&frequency);
			QueryPerformanceCounter(&start);

			string hash;

			if (variant == 1) {
				cout << "Завантаження файлу в пам'ять..." << endl;
				vector<uint8_t> fileData = readFile(filename);
				cout << endl;
				hash = hashers[choice - 1]->calculateFromMemory(fileData);
			}
			else {
				hash = hashers[choice - 1]->calculateFromFile(filename);
			}

			QueryPerformanceCounter(&end);
			double timeInSeconds = (double)(end.QuadPart - start.QuadPart) / frequency.QuadPart;

			cout << endl << "MD5 хеш: " << hash << endl;
			cout << "Час обчислення: " << timeInSeconds << " секунд" << endl;
		}


	}
	catch (const exception& e) {
		cerr << "Помилка: " << e.what() << endl;
		system("pause");
		return 1;
	}

	cout << endl;
	system("pause");
	return 0;
}