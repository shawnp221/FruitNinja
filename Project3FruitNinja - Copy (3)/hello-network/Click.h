//
// Click.h
//

// Engine includes.
#include "Button.h"

class Click : public df::Button {

 public:

  // Constructor.
  Click();
  
  // Called when Button clicked.
  void callback() override;
};
