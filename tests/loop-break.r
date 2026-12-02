main()
{
  int count = 0;
  while (count < 8) {
    ++count;
    if (count == 2) break;
    if (count == 4) break;
  }
  drive(10, count);
  for (int index = 0; index < 8; ++index) {
    if (index == 3) break;
  }
  drive(20, index);
  int visits = 0;
  for (int round = 0; round < 3; ++round) {
    while (true) {
      ++visits;
      if (round == 1) break;
      ++visits;
      break;
    }
  }
  drive(30, visits);
  while (true) ;
}
