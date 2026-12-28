// This file is part of the brlaser printer driver.
//
// brlaser is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// brlaser is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with brlaser.  If not, see <http://www.gnu.org/licenses/>.

#ifndef LUT_H
#define LUT_H

#include <stdint.h>
#include <array>
#include <memory>
#include <string>

class lut {
 public:
  typedef std::array<uint8_t, 32 * 32> tile;
  virtual ~lut() {}
  virtual tile generate() const = 0;
};

class lut_0300_g09 : public lut {
 public:
  tile generate() const override;
};

class lut_0300_t09 : public lut {
 public:
  tile generate() const override;
};

class lut_0600_g09 : public lut {
 public:
  tile generate() const override;
};

class lut_0600_t09 : public lut {
 public:
  tile generate() const override;
};

class lut_hq1200_g09 : public lut {
 public:
  tile generate() const override;
};

class lut_hq1200_t09 : public lut {
 public:
  tile generate() const override;
};

// The generated approximation of a LUT file of the 2130 family (09), or nullptr.
std::unique_ptr<lut> make_generated_lut(const std::string &name);

#endif  // LUT_H
