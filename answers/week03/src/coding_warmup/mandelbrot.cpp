#include <omp.h>

#include <complex>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

constexpr int width = 4000;
constexpr int height = width;

int compute_pixel(int x, int y) {  // compute the gray value of a pixel
  complex<double> point(2.0 * x / width - 1.5, 2.0 * y / height - 1.0);
  complex<double> z(0, 0);
  constexpr int iterations = 100;
  int nb_iter = 0;
  // test if point in mandelbrot set
  while (abs(z) < 2 && nb_iter < iterations) {
    z = z * z + point;
    nb_iter++;
  }
  // white color (255) if point in mandelbrot set, else a shade of gray
  return (255 * nb_iter) / iterations;
}

int main() {  // generate mandelbrot pgm (portable graymap)
  const string image_name = "mandelbrot.pgm";
  remove(image_name.c_str());  // remove file from disk
  const double start = omp_get_wtime();

  // look-up table: gray value -> "value\n", avoids the slow int-to-text
  // formatting of operator<< for every single pixel
  vector<string> look_up(256);
  for (int v = 0; v < 256; ++v) look_up[v] = to_string(v) + "\n";

  // every row becomes its own string, so formatting runs in parallel too
  vector<string> rows(height);
#pragma omp parallel for schedule(dynamic)  // rows differ in cost (dynamic balances it)
  for (int i = 0; i < height; i++) {
    string &row = rows[i];
    row.reserve(width * 4);  // max. "255\n" per pixel, so no reallocation
    for (int j = 0; j < width; j++) {
      row += look_up[compute_pixel(j, i)];
    }
  }

  ofstream image(image_name, ios::binary);  // file output stream
  if (image.is_open()) {
    image << "P2\n" << width << " " << height << " 255\n";  // pgm header
    for (const string &row : rows) {
      image.write(row.data(), row.size());  // write rows in sequential order
    }
    image.close();  // close file output stream
  } else {
    cout << "Could not open the file!";
  }
  cout << omp_get_wtime() - start << " seconds" << endl;
}
