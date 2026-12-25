Input script(int k) {
    float axis = k < 36 ? 0 : k < 104 ? .4f : k < 505 ? 1.f : k < 560 ? 0 : k < 690 ? -1.f : 0;
    bool jump = (k >= 60 && k < 63) || (k >= 158 && k < 192) || (k >= 212 && k < 249) ||
                (k >= 274 && k < 311) || (k >= 390 && k < 414) || (k >= 452 && k < 462) ||
                (k >= 636 && k < 679);
    return {axis, jump, false};
}
