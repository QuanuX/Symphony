# SDV C++ intent

A host should be able to keep data local, try a different provider and compare two decisions without changing the original evidence. These libraries expose separate interfaces for provider calls, verified historical views and the optional SBV strategy handoff. Applications retain their own execution model.
