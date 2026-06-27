class Rectangle {
public:
  int width;
  int height;
  char label;

  int area() {
    int result;
    result = width * height;
    return result;
  }

  int compare(int other) {
    if (width > other) {
      return 1;
    } else {
      return 0;
    }
  }

private:
  int id;

protected:
  int tag;
};

class Shape {
public:
  int sides;
};

int main() {
  Rectangle r;
  Rectangle box;
  int total;
  int i;

  r = new Rectangle;
  box = new Shape;

  total = 0;
  i = 0;
  while (i < 10) {
    total = total + i;
    i = i + 1;
  }

  for (i = 0; i < 5; i = i + 1) {
    total = total - 1;
  }

  if (total == 45) {
    total = total / 2;
  }

  delete r;
  delete box;
  return total;
}
