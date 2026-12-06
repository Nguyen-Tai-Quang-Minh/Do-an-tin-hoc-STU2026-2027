

#include "MuonTraManager.h"
#include <cstdlib>

bool MuonTraManager::isValidDateFormat( string& dateStr)  {
    // Kiểm tra định dạng cơ bản YYYY-MM-DD (độ dài 10, vị trí '-' tại 4 và 7)
    if (dateStr.size() != 10) return false;
    if (dateStr[4] != '-' || dateStr[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (dateStr[i] < '0' || dateStr[i] > '9') return false;
    }
    int month = atoi(dateStr.substr(5, 2).c_str());
    int day = atoi(dateStr.substr(8, 2).c_str());
    if (month < 1 || month > 12 || day < 1 || day > 31) return false;
    return true;
}

long long MuonTraManager::dateToDays( string& dateStr)  {
    // Quy đổi gần đúng theo lịch Gregory để tính hiệu số ngày quá hạn
    int y = atoi(dateStr.substr(0, 4).c_str());
    int m = atoi(dateStr.substr(5, 2).c_str());
    int d = atoi(dateStr.substr(8, 2).c_str());

    if (m <= 2) {
        y -= 1;
        m += 12;
    }
    return 365LL * y + y / 4 - y / 100 + y / 400 + (153LL * m - 457) / 5 + d - 306;
}

int MuonTraManager::countActiveBorrows( DSPhieuMuon& dsPhieu,  string& cmnd)  {
    int activeCount = 0;
    LinkedListNode* curr = dsPhieu.getHead();
    while (curr != nullptr) {
        if (curr->data.CMND == cmnd && curr->data.trangthai == "BORROWED") {
            activeCount++;
        }
        curr = curr->next;
    }
    return activeCount;
}

bool MuonTraManager::lapPhieuMuon(
     string& maPhieu,
     string& cmnd,
     string& isbn,
     string& ngayMuon,
     string& ngayHenTra,
    AVLTree& sachTree,
    HashTable& docGiaTable,
    DSPhieuMuon& dsPhieu,
    TransactionArray& lichSuGD
) {
    if (maPhieu.empty() || cmnd.empty() || isbn.empty()) {
        cout << "[Loi] Ma phieu, CMND va ISBN khong duoc de trong!\n";
        return false;
    }

    if (!isValidDateFormat(ngayMuon) || !isValidDateFormat(ngayHenTra)) {
        cout << "[Loi] Ngay thang phai theo dinh dang YYYY-MM-DD!\n";
        return false;
    }

    if (dateToDays(ngayHenTra) < dateToDays(ngayMuon)) {
        cout << "[Loi] Ngay hen tra khong duoc nho hon ngay muon!\n";
        return false;
    }

    // 1. Kiểm tra trùng mã phiếu
    if (dsPhieu.searchTicket(maPhieu) != nullptr) {
        cout << "[Loi] Ma phieu '" << maPhieu << "' da ton tai!\n";
        return false;
    }

    // 2. Kiểm tra độc giả tồn tại
    if (docGiaTable.search(cmnd) == nullptr) {
        cout << "[Loi] Khong tim thay doc gia co CMND: " << cmnd << "\n";
        return false;
    }

    // 3. Kiểm tra giới hạn số sách đang mượn của độc giả
    int currentBorrowed = countActiveBorrows(dsPhieu, cmnd);
    if (currentBorrowed >= MAX_BORROW_PER_READER) {
        cout << "[Loi] Doc gia da muon toi da " << MAX_BORROW_PER_READER
             << " cuon sach chua tra!\n";
        return false;
    }

    // 4. Kiểm tra sách tồn tại và còn số lượng
    AVLNode* bookPtr = sachTree.search2(isbn);
    if (bookPtr == nullptr) {
        cout << "[Loi] Khong tim thay sach co ISBN: " << isbn << "\n";
        return false;
    }
    if (bookPtr->Data.soluong <= 0) {
        cout << "[Loi] Sach '" << bookPtr->Data.ten << "' da duoc muon het (so luong = 0)!\n";
        return false;
    }

    // 5. Cập nhật số lượng sách, thêm phiếu mượn và ghi lịch sử
    bookPtr->Data.soluong -= 1;

    PhieuMuon pm;
    pm.maphieu = maPhieu;
    pm.CMND = cmnd;
    pm.ISBN = isbn;
    pm.ngaymuon = ngayMuon;
    pm.ngayhethan = ngayHenTra;
    pm.trangthai = "BORROWED";

    dsPhieu.addTicket(pm);

    TransactionRecord tx("TX_" + maPhieu, cmnd, isbn, "BORROW", ngayMuon);
    lichSuGD.pushBack(tx);

    cout << "[Success] Lap phieu muon '" << maPhieu << "' thanh cong! "
         << "So luong sach con lai: " << bookPtr->Data.soluong << "\n";
    return true;
}

bool MuonTraManager::traSach(
     string& maPhieu,
     string& ngayTra,
    AVLTree& sachTree,
    DSPhieuMuon& dsPhieu,
    TransactionArray& lichSuGD,
    long long& tienPhatOut
) {
    tienPhatOut = 0;

    if (!isValidDateFormat(ngayTra)) {
        cout << "[Loi] Ngay tra phai theo dinh dang YYYY-MM-DD!\n";
        return false;
    }

    PhieuMuon* ticket = dsPhieu.searchTicket(maPhieu);
    if (ticket == nullptr) {
        cout << "[Loi] Khong tim thay phieu muon co ma: " << maPhieu << "\n";
        return false;
    }

    if (ticket->trangthai == "RETURNED") {
        cout << "[Loi] Phieu muon '" << maPhieu << "' da duoc tra truoc do!\n";
        return false;
    }

    // Tính số ngày quá hạn và tiền phạt
    long long daysDue = dateToDays(ticket->ngayhethan);
    long long daysActual = dateToDays(ngayTra);
    long long overdueDays = daysActual - daysDue;

    if (overdueDays > 0) {
        tienPhatOut = overdueDays * FINE_PER_DAY;
    } else {
        overdueDays = 0;
        tienPhatOut = 0;
    }

    // Cập nhật trạng thái phiếu mượn
    ticket->trangthai = "RETURNED";

    // Hoàn trả lại số lượng sách trong cây AVL nếu sách còn tồn tại trong danh mục
    AVLNode* bookPtr = sachTree.search2(ticket->ISBN);
    if (bookPtr != nullptr) {
        bookPtr->Data.soluong += 1;
    }

    // Ghi nhận giao dịch trả sách vào mảng động
    TransactionRecord tx("RT_" + maPhieu, ticket->CMND, ticket->ISBN, "RETURN", ngayTra);
    lichSuGD.pushBack(tx);

    cout << "[Success] Tra sach thanh cong cho phieu '" << maPhieu << "'.\n";
    if (overdueDays > 0) {
        cout << "[Canh bao] Qua han " << overdueDays << " ngay. Tien phat: "
             << tienPhatOut << " VND\n";
    } else {
        cout << "[Info] Tra sach dung han. Khong phat sinh tien phat.\n";
    }
    return true;
}
