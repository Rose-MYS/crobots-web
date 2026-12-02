main()
{
  int total = 5, visits = 0;
  bool active = true;
  drive(total, active);
  bool skip = false; // A declaration after a statement
  for (int round = 0; round < 3; ++round) {
    int weight = round + 1;
    for (int repeat = 0; repeat < 2; ++repeat) {
      total += weight;
      ++visits;
    }
  }
  for (int never = 0; never < 0; ++never) total = 99;
  if (skip) total = 98;
  drive(total, visits);
  while (true) ;
}
