#ifndef PERSON_HPP
#define PERSON_HPP


#include "Interfaces.hpp"

#include <ostream>
#include <string>


struct PersonID {
	int series;
	int number;

	explicit PersonID(int s = 0, int n = 0) noexcept : series(s), number(n) {}

	bool operator<(const PersonID& other) const noexcept {
		if (series != other.series) {
			return series < other.series;
		}
		return number < other.number;
	}

	bool operator==(const PersonID& other) const noexcept {
		return series == other.series && number == other.number;
	}

	bool operator!=(const PersonID& other) const noexcept {
		return !(*this == other);
	}

	friend std::ostream& operator<<(std::ostream& os, const PersonID& id) {
		os << "[" << id.series << "-" << id.number << "]";
		return os;
	}
};


class Student {
	private:
		PersonID id;
		std::string firstName;
		std::string lastName;
		double gpa;

	public:
		explicit Student(const PersonID& personId = PersonID(0, 0),
		                 const std::string& fName = "",
		                 const std::string& lName = "",
		                 double grade = 0.0)
			: id(personId), firstName(fName), lastName(lName), gpa(grade) {}

		PersonID getID() const noexcept { return id; }
		const std::string& getFirstName() const noexcept { return firstName; }
		const std::string& getLastName() const noexcept { return lastName; }
		double getGPA() const noexcept { return gpa; }

		bool operator<(const Student& other) const noexcept {
			return id < other.id;
		}

		bool operator==(const Student& other) const noexcept {
			return id == other.id;
		}

		bool operator!=(const Student& other) const noexcept {
			return id != other.id;
		}

		friend std::ostream& operator<<(std::ostream& os, const Student& st) {
			os << st.id << " " << st.firstName << " " << st.lastName
			   << " (GPA: " << st.gpa << ")";
			return os;
		}
};


class Teacher {
	private:
		PersonID id;
		std::string firstName;
		std::string lastName;
		std::string department;

	public:
		explicit Teacher(const PersonID& personId = PersonID(0, 0),
		                 const std::string& fName = "",
		                 const std::string& lName = "",
		                 const std::string& dept = "")
			: id(personId), firstName(fName), lastName(lName), department(dept) {}

		PersonID getID() const noexcept { return id; }
		const std::string& getFirstName() const noexcept { return firstName; }
		const std::string& getLastName() const noexcept { return lastName; }
		const std::string& getDepartment() const noexcept { return department; }

		bool operator<(const Teacher& other) const noexcept {
			return id < other.id;
		}

		bool operator==(const Teacher& other) const noexcept {
			return id == other.id;
		}

		bool operator!=(const Teacher& other) const noexcept {
			return id != other.id;
		}

		friend std::ostream& operator<<(std::ostream& os, const Teacher& tc) {
			os << tc.id << " " << tc.firstName << " " << tc.lastName
			   << " (Dept: " << tc.department << ")";
			return os;
		}
};


template <>
struct Hasher<PersonID> {
	size_t operator()(const PersonID& id) const noexcept {
		size_t h1 = std::hash<int>()(id.series);
		size_t h2 = std::hash<int>()(id.number);
		return h1 * static_cast<size_t>(1000003) + h2;
	}
};


#endif